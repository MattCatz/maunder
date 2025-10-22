# `sshtunnel`
Fork of: https://github.com/openwrt/packages/blob/master/net/sshtunnel/Makefile

Added two new tunnel types:
- `tunnelS` -- can forward UNIX sockets to or from remote host. Direction based of off `direction` setting.
- `tunnelM` -- uses `sshfs` to localy mount a remote folder.