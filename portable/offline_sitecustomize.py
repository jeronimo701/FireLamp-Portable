"""Keep the portable builder independent of system Python and networking."""
import os
import socket
import sys

for stream in (sys.stdout, sys.stderr):
    if hasattr(stream, "reconfigure"):
        stream.reconfigure(encoding="utf-8", errors="replace")

if os.environ.get("FIRELAMP_OFFLINE") == "1":
    _connect = socket.socket.connect
    _connect_ex = socket.socket.connect_ex
    _getaddrinfo = socket.getaddrinfo

    def _local(address):
        return isinstance(address, tuple) and address[0] in (
            "127.0.0.1", "::1", "localhost"
        )

    def connect(self, address):
        if not _local(address):
            raise OSError("FireLamp portable: network access is disabled")
        return _connect(self, address)

    def connect_ex(self, address):
        if not _local(address):
            return 10051
        return _connect_ex(self, address)

    def getaddrinfo(host, *args, **kwargs):
        if host not in (None, "localhost", "127.0.0.1", "::1"):
            raise OSError("FireLamp portable: DNS access is disabled")
        return _getaddrinfo(host, *args, **kwargs)

    socket.socket.connect = connect
    socket.socket.connect_ex = connect_ex
    socket.getaddrinfo = getaddrinfo
