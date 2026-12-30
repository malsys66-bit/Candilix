"""Fails if a program file needs a Windows function that Windows 7 does not have.

usage: check_windows7.py <program folder> <Windows.Win32.winmd>
"""
import pathlib
import re
import sys

import dnfile
import pefile

folder = pathlib.Path(sys.argv[1])
meta = dnfile.dnPE(sys.argv[2]).net.mdtables

# Which Windows version brought each function, from Microsoft's own metadata
minimum = {}
for row in meta.CustomAttribute:
    parent = row.Parent
    if parent is None or parent.table is None or parent.table.name != "MethodDef":
        continue
    kind = row.Type.row
    owner = getattr(getattr(kind, "Class", None), "row", None)
    if owner is None or str(owner.TypeName) != "SupportedOSPlatformAttribute":
        continue
    value = row.Value.value if hasattr(row.Value, "value") else row.Value
    found = re.search(rb"windows(\d+)\.(\d+)(?:\.(\d+))?", bytes(value))
    if found:
        minimum[parent.row_index] = tuple(int(n or 0) for n in found.groups())
since = {}
for row in meta.ImplMap:
    index = row.MemberForwarded.row_index
    since[str(row.ImportName).lower()] = minimum.get(index)
print(f"{len(since)} Windows functions known, {sum(v is not None for v in since.values())} with a version")
assert since.get("getsystemtimepreciseasfiletime", (0,)) > (6, 1, 99), "The metadata was not understood"
assert (since.get("createfilew") or (0,)) < (6, 2), "The metadata was not understood"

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
        (problems if path.suffix.lower() == ".exe" else late).append(f"{path.name}: marked for Windows {wanted}")
    for attribute, target in (("DIRECTORY_ENTRY_IMPORT", problems), ("DIRECTORY_ENTRY_DELAY_IMPORT", late)):
        for entry in getattr(pe, attribute, []):
            dll = entry.dll.decode().lower()
            if dll in own:
                continue
            system.add(dll)
            if dll.startswith(("api-ms-", "ext-ms-")):
                target.append(f"{path.name}: needs {dll}, which is not included")
            for item in entry.imports:
                name = item.name.decode() if item.name else ""
                version = since.get(name.lower())
                if version and version > (6, 1, 9999):
                    target.append(f"{path.name}: {dll} {name} needs Windows {'.'.join(map(str, version))}")
print("Runtime files included:", ", ".join(sorted(n for n in own if n.startswith(("ucrt", "vcruntime", "msvcp", "concrt")))),
      "and", sum(n.startswith("api-ms-win-") for n in own), "api-ms-win files")
print("Windows files used:", ", ".join(sorted(system)))
print("\nOnly when used:")
print("\n".join(late) or "nothing")
print("\nNeeded to start:")
print("\n".join(problems) or "nothing newer than Windows 7")
sys.exit(bool(problems))
