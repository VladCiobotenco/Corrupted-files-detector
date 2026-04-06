# Executable Integrity Monitor

A C-based system utility designed to monitor a directory for executable files and ensure their integrity. It acts as a basic "integrity guard" by creating temporary snapshots and comparing them after a set interval to detect unauthorized modifications.

---

## ## Overview
The **Executable Integrity Monitor** watches a target directory (defaulting to `..`) for regular files with execution permissions. It periodically checks if these files have been altered and removes any file that fails the binary integrity check.

## ## Key Features
* **Targeted Monitoring:** Filters specifically for executable files using system masks (`S_IXUSR`, `S_IXGRP`, or `S_IXOTH`).
* **Snapshot Validation:** Uses a binary "copy-then-compare" method (`memcmp`) to detect changes.
* **Automated Remediation:** Automatically deletes files identified as corrupted or modified.
* **Graceful Shutdown:** Implements signal handling (`SIGINT`, `SIGTERM`) to clean up temporary snapshots before exiting.

---

## ## How It Works
1. **Scanning:** Scans the `monitored_dir` for regular executable files.
2. **Snapshot:** Creates a temporary copy of each executable, suffixed with `_copy`.
3. **Wait Period:** The process pauses for a defined `WAIT_TIME` (default: 10s).
4. **Verification:** Compares the original file against the snapshot. 
5. **Cleanup:** * If files differ: The original is deleted and a counter is incremented.
    * The temporary `_copy` is deleted regardless of the outcome.

---

## ## Technical Specifications

### ### Configuration
The following constants can be adjusted in the source code:

| Constant | Description | Default Value |
| :--- | :--- | :--- |
| `BUFFER_SIZE` | Buffer size for file I/O | 4096 bytes |
| `WAIT_TIME` | Seconds between snapshot and check | 10 |
| `monitored_dir` | The directory path to monitor | `".."` |

### ### System Requirements
* **OS:** Linux / Unix-based systems.
* **Compiler:** GCC or any standard C compiler.
* **Permissions:** May require `sudo` depending on the target directory permissions.

---

## ## Installation & Usage

### ### 1. Compilation
```bash
gcc -o monitor integrity_monitor.c
