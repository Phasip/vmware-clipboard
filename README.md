# vmware-clipboard

A lightweight/non-gui command-line tool for setting the host clipboard from a VMware guest system.
Note, does not require sudo or open-vm-tools to be installed. Seems to work OK even when vmtoolsd is running.

## Overview

`vmware-clipboard` enables VMware guest systems to programmatically set clipboard content on the host machine. The tool uses the VMware backdoor protocol to communicate directly with the host, verifying that clipboard data was successfully transferred.

## Building

```bash
git clone https://github.com/phasip/vmware-clipboard.git
cd vmware-clipboard 
git submodule update --init --recursive
make
```

## Usage

Set clipboard from command-line argument:
```bash
./vmware-clipboard "hello host"
```

Set clipboard from stdin:
```bash
echo "hello host" | ./vmware-clipboard
```

The tool automatically verifies that the host clipboard matches the sent data and retries if necessary. Note that reading host clipboard content only works when user switches focus from guest to host and back, so it is likely the clipboard is set before verification succeeds.