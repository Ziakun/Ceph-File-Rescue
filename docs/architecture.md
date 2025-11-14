# How recovery works

Ceph File Rescue has one desktop workspace and one session helper. The helper is an owned child of the application, not a persistent service. It runs the native Ceph and libguestfs calls sequentially; the UI exchanges requests and results over private process pipes.

| Component | Responsibility |
| --- | --- |
| `src/ceph/cephClient.*` | Own librados/librbd handles; discover pools, format-2 images and user snapshots; resolve source identities; encode the QEMU RBD source. |
| `src/filesystem/snapshotFilesystem.*` | Own one libguestfs handle, discover filesystems, mount ext4 read-only, list a directory, preview bounded text and download a file. |
| `src/session/worker.*` | Dispatch serialized session operations and verify the selected source before and after filesystem work. |
| `src/session/workerClient.*` | Own the helper process group, private pipes, timeouts and temporary appliance directory. |
| `src/session/recoveryController.*` and related action/response files | Coordinate user selections, navigation, progress, profiles and completed recovery results. |
| `src/session/localOutput.*` | Own the selected output transaction and its unique partial file. |
| `src/ui/` and `qml/` | Present real backend state, virtualize/filter the current directory and persist independent text-size settings. |
| `lng/English.ini` | Supply application labels, help, stages and functional errors. |

## Source identity and transport

A selection records the cluster FSID, pool ID, image ID, snapshot ID and original names. Native handles are reopened by name for identity checks around opening and each operation. A missing or changed source invalidates the session; there is no fallback to HEAD.

The direct libguestfs backend forwards the encoded `pool/image@snapshot` export name to QEMU's RBD driver. Pool, image and snapshot names retain their raw bytes. Reserved RBD syntax characters are escaped independently of shell syntax. No interpolated shell command launches the helper or appliance. Non-default RBD namespaces are outside the supported source contract.

This path opens by name. Checks detect observed changes but do not make reads permanently ID-pinned or eliminate all rename/delete/recreate races. Source objects must remain stable during recovery.

## Credentials and reads

Native discovery and QEMU use the same absolute configuration path and CephX identity. Credentials remain in the existing configuration/keyring route: raw keys are not supplied as libguestfs secrets or copied into saved profiles. Inherited Ceph/libguestfs override variables are removed from the helper's environment to keep this opening path explicit. The profile stores references, not key material.

`readonly=true` attaches the source through a disposable local overlay. The ext4 mount uses `ro,noload` to avoid journal replay. The application does not repair filesystems or call source-data-write, rollback, snapshot-creation or configuration-changing operations. A QEMU/librbd client may still register normal image-watch metadata and require the corresponding permissions.

The appliance is a small QEMU virtual machine. It interprets the filesystem without starting the original guest OS. Its guest network is disabled; the host-side QEMU RBD driver accesses Ceph.

## Browsing and extraction

Only the requested directory is loaded. libguestfs returns a complete directory result subject to its protocol size limit; there is no invented server-side paging. Metadata is requested in batches. The Qt list creates visible delegates, and filename filters operate on the loaded directory.

Guest path identity is carried as base64-encoded bytes, separately from display text. A lossy display conversion cannot select a different file. Symlinks and special files are not treated as regular-file extraction candidates. Preview reads at most 64 KiB and displays plain UTF-8 text or a binary-content message.

The UI creates a unique partial file in the destination directory and keeps its descriptor open. The helper downloads to that descriptor through `/proc`, so it does not reopen a freely replaceable temporary pathname. The UI checks the completed transfer and expected byte count, syncs file data and finalizes the selected output. New destinations use `renameat2` with `RENAME_NOREPLACE`. Existing regular files require confirmation, and their observed identity, size and modification time are checked again before replacement. Concurrent edits to a confirmed destination should be avoided; this is not a general transaction lock against other applications.

Cancellation stops this session's private helper/appliance process group and removes its owned partial output. The session then needs reconnecting. No unrelated QEMU processes are targeted. An application or machine crash can leave an orphaned partial file; such a file is not a successful recovery result.
