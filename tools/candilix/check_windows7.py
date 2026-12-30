"""Fails if a program file needs a Windows function that Windows 7 does not have.

usage: check_windows7.py <program folder>
"""
import pathlib
import sys

import pefile

folder = pathlib.Path(sys.argv[1])
# Which Windows version brought each function that Windows 7 does not have
since = {}
for line in (pathlib.Path(__file__).parent / "newer_than_windows7.txt").read_text().splitlines():
    if not line.startswith("#"):
        name, number = line.split()
        since[name.lower()] = number
# Microsoft's list gives Windows 8.1 for these, but they are the ordinary network
# functions that every Windows since 2000 or XP has
for name in """
WSAAccept WSACleanup WSAConnect WSAGetLastError WSAHtonl WSAIoctl WSANtohl WSANtohs
WSARecv WSARecvFrom WSASend WSASendTo WSASetLastError WSASocketW WSAStartup __WSAFDIsSet
accept bind closesocket freeaddrinfo getaddrinfo gethostbyaddr gethostbyname gethostname
getnameinfo getpeername getservbyname getservbyport getsockname getsockopt htonl htons
inet_addr inet_ntoa ioctlsocket listen ntohl ntohs recv recvfrom select send sendto
setsockopt shutdown socket
""".split():
    since.pop(name.lower(), None)
assert "getsystemtimepreciseasfiletime" in since and "createfilew" not in since

files = [p for p in folder.rglob("*") if p.suffix.lower() in (".exe", ".dll")]
own = {p.name.lower() for p in files}
problems, late, system = [], [], set()
for path in sorted(files):
    pe = pefile.PE(str(path), fast_load=True)
    pe.parse_data_directories([
        pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"],
        pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT"]])
    wanted = (pe.OPTIONAL_HEADER.MajorSubsystemVersion, pe.OPTIONAL_HEADER.MinorSubsystemVersion)
    if wanted > (6, 1):
        # Windows' loader only looks at this for programs, and for its own files it is always 10
        if path.name.lower().startswith("api-ms-win-"):
            continue
        (problems if path.suffix.lower() == ".exe" else late).append(f"{path.name}: marked for Windows {wanted}")
    for attribute, target in (("DIRECTORY_ENTRY_IMPORT", problems), ("DIRECTORY_ENTRY_DELAY_IMPORT", late)):
        for entry in getattr(pe, attribute, []):
            dll = entry.dll.decode().lower()
            # These only pass the call on to Windows, so the function must be there
            forwards = dll.startswith("api-ms-win-core-")
            if dll in own and not forwards:
                continue
            if dll not in own:
                system.add(dll)
            if dll not in own and dll.startswith(("api-ms-", "ext-ms-")):
                target.append(f"{path.name}: needs {dll}, which is not included")
            for item in entry.imports:
                name = item.name.decode() if item.name else ""
                version = since.get(name.lower())
                if version:
                    target.append(f"{path.name}: {dll} {name} needs Windows {version}")
print("Runtime files included:", ", ".join(sorted(n for n in own if n.startswith(("ucrt", "vcruntime", "msvcp", "concrt")))),
      "and", sum(n.startswith("api-ms-win-") for n in own), "api-ms-win files")
print("Graphics files included:", ", ".join(sorted(n for n in own if "d3dcompiler" in n or "egl" in n or "gles" in n)))
print("Windows files used:", ", ".join(sorted(system)))
print("\nOnly when used:")
print("\n".join(late) or "nothing")
print("\nNeeded to start:")
print("\n".join(problems) or "nothing newer than Windows 7")
sys.exit(bool(problems))
