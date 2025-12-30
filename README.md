<p align="center">
  <img src="docs/images/cover.svg" alt="Ceph File Rescue - bring one file back from an existing RBD snapshot" width="100%">
</p>

<p align="center">
  <strong>Native Qt desktop</strong> &nbsp; / &nbsp; <strong>Ubuntu Linux</strong> &nbsp; / &nbsp; <strong>Existing Ceph RBD snapshots</strong>
</p>

<p align="center">
  <a href="#why-this-app">Why this app</a> ·
  <a href="#the-recovery-workflow">Recovery workflow</a> ·
  <a href="#presentation">Presentation</a> ·
  <a href="#build-and-run">Build and run</a> ·
  <a href="#supported-sources">Supported sources</a> ·
  <a href="#verification">Verification</a>
</p>

---

## Why this app

**Recover one file from a Ceph RBD snapshot without manually mapping and mounting a virtual disk.**

You need an older version of a file. Ceph has the snapshot containing it. Getting that file onto your computer still requires opening the virtual disk and finding the right filesystem inside it.

Ceph File Rescue brings those steps into one desktop window: choose a snapshot, browse its files, preview the file you need and save it locally.

### When you need it

A configuration file inside a VM has been overwritten during an update. A deployment has replaced a working script. Someone has deleted a document that still exists in an earlier snapshot.

Meanwhile, the VM has accumulated newer data that you need to keep. Rolling the whole disk back would also replace changes made since the snapshot. You only need the old file, so you can inspect it, compare versions or put it back yourself. [Ceph snapshot and rollback documentation](https://docs.ceph.com/en/tentacle/rbd/rbd-snapshot/).

**For example:** yesterday's snapshot contains the working service configuration. Today's VM contains newer application data. Open yesterday's snapshot, save the configuration to your computer and leave the current VM disk as it is.

The snapshot must already contain the file you want to recover.

### The manual route with Ceph's RBD tools

RBD provides block-level access to images and snapshots. It does not interpret the filesystems or files stored inside a VM disk. [Ceph RBD documentation](https://docs.ceph.com/en/tentacle/rbd/rbd-snapshot/).

For a straightforward Linux disk, a manual recovery through host device mapping involves:

1. Find the pool, image and snapshot containing the required version.
2. Map that snapshot as a read-only block device using `rbd device map` or `rbd-nbd`.
3. Inspect the disk layout and identify the partition containing the file.
4. Create a mount point and mount the filesystem with appropriate read-only options.
5. Find the file and copy it to your destination.
6. Unmount the filesystem and remove the device mapping.

Ceph documents snapshot mapping and unmapping separately from filesystem access. For ext4, preventing journal replay also requires attention to mount options such as `ro,noload`. [RBD mapping commands](https://docs.ceph.com/en/tentacle/man/8/rbd/), [ext4 mount options](https://www.kernel.org/doc/html/latest/admin-guide/ext4.html#options).

### The same task in Ceph File Rescue

**Connect → choose pool, image and snapshot → open an ext4 filesystem → find and preview the file → Save.**

The application handles filesystem discovery, read-only access and session cleanup. You browse folders visually and choose where the recovered file should go. There is no host block-device mapping or mount point to manage manually.

The workflow reads the existing snapshot without rolling back the VM, creating a Ceph clone or exporting the entire disk.

Existing tools such as `guestfish` and `virt-copy-out` also support file extraction. Ceph File Rescue provides a graphical workflow for selecting an RBD snapshot and finding the file inside it. [virt-copy-out documentation](https://libguestfs.org/virt-copy-out.1.html).

The application uses native Ceph libraries for discovery and libguestfs with QEMU's RBD driver to read the selected snapshot. A small QEMU appliance interprets the filesystem; the original guest OS is not started.

## How this project relates to Ceph

Ceph File Rescue is a separate client application. It uses the original project's installed **librados** and **librbd** libraries to communicate with your Ceph cluster, discover sources and resolve their identities. **QEMU's existing RBD driver** supplies block reads to **libguestfs**, which interprets the filesystems inside the selected virtual disk.

The repository does not fork, replace or modify `ceph/ceph`. A Ceph cluster must already exist and remain reachable; installing this desktop app does not create one. During normal recovery the app contacts that configured cluster. It does not need to contact the upstream GitHub repository to recover a file.

The application owns the graphical recovery workflow and local output handling. Ceph owns the distributed storage, QEMU owns the RBD block driver, and libguestfs owns filesystem discovery and access. All of these runtime libraries remain separate installed dependencies.

| An earlier point in time | One file to your computer | Your current VM stays as it is |
| --- | --- | --- |
| Select an existing user snapshot. | Browse, recognize and save a regular file. | No rollback, temporary clone or whole-disk export. |

> **Verification status:** the Release application builds and runs, and the local output and helper checks pass. Recovery from a live Ceph RBD snapshot has not yet been verified. See [what was checked](#verification).

<p align="center">
  <img src="docs/screenshots/workspace.png" alt="The actual Ceph File Rescue workspace before connecting to a cluster" width="100%">
  <br><sub>The recovery workspace, captured from the built Qt application. No cluster or snapshot is loaded in this image.</sub>
</p>

## The recovery workflow

<p align="center">
  <img src="docs/images/workflow.svg" alt="Connect, select pool image and snapshot, open a filesystem, browse to a file, and save locally" width="100%">
</p>

1. **Connect.** Choose a connection profile, or configure an existing Ceph configuration file and CephX identity.
2. **Select the source.** Search for a pool and image, then choose a snapshot with its timestamp.
3. **Open the snapshot.** Choose a detected ext4 filesystem. Each device is browsed independently; paths refer to that filesystem.
4. **Find the file.** Open folders, use Back/Up or enter a path. Filter the current directory by filename. Select a regular file for a plain-text preview, capped at 64 KiB.
5. **Save File As.** Press **Save**, choose a local destination and confirm replacement if a regular file already exists. The completed download is checked against the source byte count before the output is published. **Folder** opens its containing directory.

The selected snapshot stays visible. **Details** exposes copyable cluster FSID, pool ID, image ID, snapshot ID and connection references. **Appearance** independently adjusts source navigation, headings and content from -2 to +4 pixels; settings persist for this application.

**Cancel** stops the session helper and its appliance, removes its partial output and leaves the chosen destination unpublished. Reconnect to continue with a new session.

### What happens at each step

| Step | What you choose | What the application actually does | Visible result |
| --- | --- | --- | --- |
| Connect | A saved profile or a configuration path and CephX identity | Starts the owned helper, loads the configuration, connects with librados and requests the visible pools | Connected state, an empty pool list, or a connection/configuration error |
| Pool | A pool from the default namespace path | Opens a native pool context and lists RBD images | Image choices or an access/empty result |
| Image | An existing image | Opens it read-only, checks the RBD image format and lists user snapshots | Snapshot names with timestamps, or no available snapshots |
| Snapshot | An existing user snapshot | Refreshes native identities, rejects a qcow2 container, adds the encoded snapshot source to libguestfs and launches its direct QEMU appliance | Detected filesystems or a source/appliance error |
| Filesystem | A detected ext4 device | Mounts it with `ro,noload` and reads its root directory | A file list relative to that filesystem |
| File | A regular file in the list | Reads bounded preview data; it keeps the exact guest path separate from its displayed name | Plain text, a truncation note, or a binary-content message |
| Save | A local destination | Downloads to an owned partial file, checks completion and byte count, then finalizes the selected output | A real success state and containing-folder action, or a failure/cancellation state |

Changing a source while it is open starts with closing that session. A hidden popup, search query or font-size change does not deliberately choose a different source. **Back** returns to a successfully opened directory; **Up** moves toward the selected filesystem's root. The path field never claims that independent devices form a reconstructed complete VM filesystem.

### Preview, filenames and large files

The preview helps identify a small configuration or text document. It reads no more than 64 KiB, renders plain UTF-8 text and does not execute guest programs. Saving a large regular file downloads its complete contents; the preview limit does not become an output limit.

Filesystem filenames need not be valid display text. Internally, the application carries the original path bytes separately from the visible name. Two names that look the same after a lossy display conversion still refer to separate rows and exact source paths.

Directory loading is lazy: opening a directory does not trigger a scan of the entire disk. libguestfs returns a whole directory within its API/protocol limit, and the application requests entry metadata in batches. Qt creates the visible row delegates. The filename filter works on that current directory; it is not a disk-wide search or unlimited remote paging.

## Connect using your existing Ceph configuration

The desktop host needs network access to the configured monitor **and OSD** addresses. Monitor reachability alone does not establish that image data is readable.

In **Configure**, enter an absolute configuration path, for example `/etc/ceph/ceph.conf`, and a full CephX identity such as `client.rescue`. Keep credentials in the existing keyring referenced by that configuration. Only the profile name, configuration path and identity are stored in QSettings; keys are not saved by the application.

A configuration supplied by your cluster administrator might have this structure. The monitor placeholder must be replaced with that cluster's actual configured addresses; this is a structural example, not a tested cluster configuration:

```ini
[global]
mon_host = <monitor addresses supplied by your administrator>

[client.rescue]
keyring = /etc/ceph/ceph.client.rescue.keyring
```

The normal desktop user must be able to read the selected configuration and its referenced keyring. Enter the full `client.rescue` identity in the app; the transport supplies the corresponding `rescue` user ID to QEMU. The supported identity field accepts the `client.name` form using letters, digits, dot, underscore and hyphen.

Native discovery and QEMU use the same configuration and identity. Successful pool/image discovery does not prove that QEMU can open the selected snapshot. Some QEMU/librbd combinations register an image watch and require permissions beyond data reads. No CephX permission profile has been verified against a live cluster here. Have the administrator diagnose the intended identity; the application never changes capabilities or asks for global administrator access.

The helper receives a scoped environment. It removes inherited Ceph/libguestfs override variables that could silently select a different connection path. Raw keys are not placed into libguestfs secret parameters or saved profile fields. Error messages avoid echoing configuration contents and raw backend command output.

### Source identity and changes during a session

The source selection carries its cluster FSID, pool ID, image ID, snapshot ID and original names. The native reader reopens the source by name for identity comparisons around opening and filesystem operations. A changed or unavailable identity invalidates the session rather than publishing results under the old selection.

This does not make the QEMU source permanently ID-pinned. Its supported opening path uses image and snapshot names. Do not rename, delete or recreate the source objects during recovery. The app detects observed changes and missing snapshots, but it does not claim to eliminate every race between independent cluster operations.

<p align="center">
  <img src="docs/screenshots/connection.png" alt="Connection dialog with a configuration path and CephX identity, without a raw key field" width="100%">
  <br><sub>A real connection dialog. Configuration and identity are references; credentials stay in the existing keyring.</sub>
</p>

## Build and run

The environment used for the build was **Ubuntu 26.04 x86-64**, GCC **15.2.0**, CMake **4.2.3**, Qt **6.11.1**, Ceph client libraries **20.2.0**, libguestfs **1.58.1** and QEMU **10.2.1**. Ubuntu 24.04 compatibility has not been checked.

Install system dependencies:

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake pkg-config \
  librados-dev librbd-dev libguestfs-dev libguestfs-tools qemu-block-extra
```

Install the **Qt 6.11.1 GCC 64-bit desktop kit** separately. The application uses Qt Core, Gui, Quick and QuickControls2. The small checks additionally use Qt Test. A different Qt patch version does not satisfy this build's exact baseline.

```bash
git clone https://github.com/Ziakun/Ceph-File-Rescue.git
cd Ceph-File-Rescue

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.11.1/gcc_64" \
  -DLOGS=OFF -DBUILD_TESTING=ON
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure

./build/bin/CephFileRescue
```

Adjust `CMAKE_PREFIX_PATH` to the Qt installation on your machine. The executable contains its QML and English text resources, but still requires the installed Qt, Ceph and libguestfs runtime libraries. This is not a dependency-free standalone binary.

libguestfs also needs its appliance packages, a readable host kernel and QEMU with RBD support. Access to `/dev/kvm` permits hardware acceleration. Diagnose appliance installation independently with:

```bash
libguestfs-test-tool
qemu-img --help
```

The QEMU supported-format list must include `rbd`. Run the desktop application as your normal user. Do not solve an appliance or Ceph permission failure by running the entire interface as root.

On the checked host, the first appliance self-test failed because the kernels under `/boot` were readable only by root. The test passed with an unmodified, readable copy of the official Ubuntu `linux-image-7.0.0-44-generic` package's kernel and the matching installed modules. If your host has the same restriction, point supermin at a readable matching kernel copy when starting the app:

```bash
SUPERMIN_KERNEL=/path/to/readable/vmlinuz-7.0.0-44-generic \
SUPERMIN_MODULES=/lib/modules/7.0.0-44-generic \
./build/bin/CephFileRescue
```

Use the version matching your available kernel and modules. This does not change the running host kernel or require broader permissions for the desktop application.

Ordinary Release builds use `LOGS=OFF`. For an explicitly chosen diagnostic build, configure with `-DLOGS=ON`; reset it with `cmake -S . -B build -DLOGS=OFF` and rebuild. The current application returns functional errors to the interface and does not create persistent diagnostic logs or store raw keys.

## Architecture and data handling

The C++20 application contains the QML workspace and an internal helper mode. The UI starts that helper automatically through private process pipes. The helper owns native Ceph and libguestfs handles and executes session requests sequentially, so filesystem I/O and appliance startup do not run on the GUI thread. There is no separate database server or persistent application service to start manually.

| Boundary | Owner and behavior |
| --- | --- |
| UI and presentation state | Product-owned dark QML controls, file selection, details, bounded preview and QSettings for non-secret profile references and text sizes |
| Native Ceph access | RAII-owned librados/librbd handles for connection, discovery, format checks, snapshot identity and the encoded RBD source |
| Filesystem engine | One libguestfs handle with the direct backend, a raw read-only drive and read-only ext4 mounts |
| Worker transport | Structured requests over private pipes, one pending operation, bounded responses, timeouts and owned process-group cleanup |
| Local output | A unique partial file in the destination directory, a held descriptor, completion/size checks and controlled finalization |

The source drive uses `readonly=true`: appliance-side writes go into a disposable local overlay. The ext4 mount uses `ro,noload` to avoid journal replay. The code does not invoke source-data writes, rollback, snapshot creation or repair. A client may still register normal image-watch metadata while opening or closing the source; that is why the permission discussion distinguishes logical data reads from watch requirements.

### How a local save finishes

The UI reserves a unique partial file in the destination directory and keeps its descriptor open. The helper downloads to that exact file through `/proc`, so a freely replaceable temporary pathname does not choose the output inode. After download succeeds, the UI checks the final expected byte count and syncs the data before finalization.

A new destination uses a no-clobber rename. An existing regular file requires confirmation and an observed identity/size/modification-time recheck. The application preserves the original modification time when the host permits it. The check is a byte-count check, not a full-image hash comparison, and the application does not promise full ACL, ownership or extended-attribute restoration.

Cancellation or a normal failure discards the owned partial output. A host or application crash may leave an orphaned partial file. Such a file does not count as a successful recovered destination and does not imply a resumable job.

### Progress, timeouts and cleanup

Opening, mounting, directory loading and preview use named stages when a meaningful percentage is unavailable. Transfer progress comes from real libguestfs events. The normal helper request deadline is 60 seconds, snapshot opening allows 180 seconds, and a file download remains cancellable without an invented fixed completion percentage. Native monitor and OSD operation timeouts are configured separately.

The helper runs in a private process group with its appliance children. Closing or cancelling a session targets that group, cleans the session's owned resources and leaves unrelated QEMU processes alone. Cancel closes the session; reconnecting begins a fresh recovery attempt.

## Supported sources

| Area | First-version contract |
| --- | --- |
| Host | Ubuntu Linux x86-64. Windows and macOS are not first-version targets. |
| Ceph source | One existing RBD format-2 image and one existing user snapshot per session. |
| Namespace | Default RBD namespace. Names are encoded for the QEMU RBD source syntax. |
| Disk contents | Raw virtual-disk contents, directly containing ext4 or ordinary disk partitions. A qcow2 container stored inside RBD is rejected. |
| Filesystem | Detected ext4 volumes, mounted read-only with journal replay disabled. Single-disk LVM may be discovered by libguestfs, but has not been checked. |
| Extraction | Existing regular files. Symlinks and special files are not treated as regular-file recovery candidates. |
| Preview | Plain UTF-8 text up to 64 KiB, with visible truncation or a binary-content message. |
| Local metadata | File bytes and original modification time when the host permits it; no promise of ACL, xattr, ownership or full mode restoration. |

The selected snapshot must **already contain the file**. This application does not scan for deleted files, repair filesystems, create snapshots or restore an entire disk. Encrypted storage, multi-disk LVM/RAID and Windows storage stacks are outside this version's scope.

Snapshots can be crash-consistent rather than application-consistent. A readable mount does not prove database consistency. An unreadable filesystem is reported as an error; no automatic repair is attempted.

Keep the source objects stable during a recovery session. Identities are rechecked around opening and filesystem operations, but the QEMU transport opens by name and is not permanently pinned to native IDs. Observed changes close the session; a missing snapshot never falls back to the current image.

## When something cannot be read or saved

| Situation | What to check |
| --- | --- |
| Missing configuration or keyring | Correct the configured path and normal-user read permissions. |
| Cluster unreachable or access denied | Check the selected identity, monitor/OSD network reachability and its existing capabilities. |
| No snapshots | Choose another image. Recovery requires an earlier user snapshot containing the file. |
| Deleted or changed source | Reconnect and select it again. The session does not switch silently to HEAD. |
| Appliance cannot start | Check libguestfs packages, host kernel readability, `/dev/kvm` access and QEMU RBD support. |
| Filesystem cannot mount | Choose an ext4 device. Do not assume a crash-consistent snapshot can be repaired or reconstructed by this app. |
| Directory too large | libguestfs returns a whole directory within its roughly 4 MiB protocol limit. An error is shown instead of a partial listing presented as complete. |
| Local output error | Check the destination folder, free space and permissions. Failed or cancelled partial output is removed. |

Do not edit or replace a confirmed local destination while a transfer is running. The app detects observed changes before replacement; it does not lock other applications out of that path. An application or machine crash may leave an owned `.partial` file, which is not a completed recovery.

<p align="center">
  <img src="docs/screenshots/configurationError.png" alt="The actual error shown when the configured Ceph configuration file does not exist" width="100%">
  <br><sub>A real failure state: the configured file is absent. No cluster connection or recovered file is implied.</sub>
</p>

## Verification

**Checked:** Release configure/build with `LOGS=OFF`; launch of the actual Qt application; the connection dialog, missing-configuration error and font-size controls; the minimum 1100 x 760 window with all three text-size offsets at +4; seven focused cases covering completed local output, confirmed replacement and changed destinations, cancellation/size mismatch, no-clobber publication, exact filename identity, real helper startup/cancellation and persisted font bounds. `libguestfs-test-tool` also completed its local appliance/disk self-test with the readable packaged kernel described above. QEMU's supported-format list includes `rbd`.

**Not checked:** authentication to a live Ceph cluster, QEMU's opening/watch permissions for a real identity, ext4 browsing inside an actual RBD snapshot, or extraction after the file has been changed or removed from HEAD. No usable cluster configuration or live source was available. A successful browse/preview screenshot and completed RBD recovery screenshot are therefore not included; all three screenshots above show states that actually ran.

These checks do not establish production reliability or performance superiority. Existing tools such as `guestfish` and `virt-copy-out` already provide extraction in other workflows; this application's value is the focused native graphical path for existing RBD snapshots.

For component ownership and the source/output contracts, see [How recovery works](docs/architecture.md). Relevant upstream references: [Ceph QEMU/RBD syntax](https://docs.ceph.com/en/tentacle/rbd/qemu-rbd/), [RBD snapshot consistency](https://docs.ceph.com/en/tentacle/rbd/rbd-snapshot/), [libguestfs API](https://libguestfs.org/guestfs.3.html) and [appliance architecture](https://libguestfs.org/guestfs-internals.1.html).

## Presentation

<p align="center">
  <a href="docs/presentation/cephFileRescueOverview.pdf"><img src="docs/presentation/overviewCover.png" alt="Cover of the detailed Ceph File Rescue presentation" width="100%"></a>
</p>

The detailed [PDF presentation](docs/presentation/cephFileRescueOverview.pdf) explains the use case, relationship to Ceph, full recovery workflow, supported sources, credential path, identity checks, file publication, architecture, build environment and verification boundaries. An [editable PowerPoint copy](docs/presentation/cephFileRescueOverview.pptx) accompanies it.

The README remains readable directly on the project page even when a viewer cannot display the PDF. Its diagrams are conceptual explanations; its three application screenshots show actual running states and carry explicit captions.
