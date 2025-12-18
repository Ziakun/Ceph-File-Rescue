<p align="center">
  <img src="docs/images/cover.svg" alt="Ceph File Rescue - bring one file back from an existing RBD snapshot" width="100%">
</p>

<p align="center">
  <strong>Native Qt desktop</strong> &nbsp; / &nbsp; <strong>Ubuntu Linux</strong> &nbsp; / &nbsp; <strong>Existing Ceph RBD snapshots</strong>
</p>

<p align="center">
  <a href="#why-this-app">Why this app</a> ·
  <a href="#the-recovery-workflow">Recovery workflow</a> ·
  <a href="#build-and-run">Build and run</a> ·
  <a href="#supported-sources">Supported sources</a> ·
  <a href="#verification">Verification</a>
</p>

---

## Why this app

**Ceph File Rescue copies an existing file from an existing Ceph RBD snapshot to your local computer.**

A configuration file has been changed or deleted in a running VM. Yesterday's snapshot still contains the version you need. Open that snapshot, browse its filesystem and save the file locally. You decide how to put the recovered file back into your working system.

The application brings filesystem-level access into a focused graphical workflow. It uses native Ceph libraries for discovery and libguestfs with QEMU's RBD driver to read the selected snapshot. A small QEMU appliance interprets the filesystem; the original guest OS is not started.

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

## Connect using your existing Ceph configuration

The desktop host needs network access to the configured monitor **and OSD** addresses. Monitor reachability alone does not establish that image data is readable.

In **Configure**, enter an absolute configuration path, for example `/etc/ceph/ceph.conf`, and a full CephX identity such as `client.rescue`. Keep credentials in the existing keyring referenced by that configuration. Only the profile name, configuration path and identity are stored in QSettings; keys are not saved by the application.

Native discovery and QEMU use the same configuration and identity. Successful pool/image discovery does not prove that QEMU can open the selected snapshot. Some QEMU/librbd combinations register an image watch and require permissions beyond data reads. No CephX permission profile has been verified against a live cluster here. Have the administrator diagnose the intended identity; the application never changes capabilities or asks for global administrator access.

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
