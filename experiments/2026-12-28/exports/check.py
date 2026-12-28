"""Who answers each export a game's module calls, on Tabula: python3 check.py [<library>[:<numbers>] ...]

The census (docs/census.md) has the exports that games' own modules call under Sony's BIOS.
This takes the same counts, Project Emotion's build/usage-<the held image>, and says of each
call who would answer it on Tabula: a module on the game's own disc that exports the library,
found in its *.IRX files and its module images; or Tabula's core, for a game whose image has
no LOADCORE; or one of Tabula's pieces (iop/modules), for a game that brings its own core.
An export is unwritten if Tabula's table has `not_written` at its number or ends before it.
A module kept inside another file of a disc isn't found, as a caller or as what answers.
Tabula's security piece keeps its table in C (iop/secrman.c), exports 4 to 6 written, and
shows here as not found. With libraries named, each of their exports is listed with the games and the callers.
"""
import importlib.machinery, importlib.util, pathlib, re, subprocess, collections, struct, sys, tomllib
R=pathlib.Path("/home/naomi/Projects/Emulation/project-tabula"); E=R.parent/"project-emotion"
sys.path.insert(0,str(R/"scripts"))
ld=importlib.machinery.SourceFileLoader("census",str(R/"scripts/census")); sp=importlib.util.spec_from_loader("census",ld); C=importlib.util.module_from_spec(sp); ld.exec_module(C)
# Tabula's tables
core={}; pieces={}; tables=core
def parse(text,where):
    tables=core if where=="exports.S" else pieces
    cur=None
    for line in text.splitlines():
        line=line.split("#")[0] if not line.lstrip().startswith("#include") else line
        m=re.search(r'\.ascii\s+"([a-z0-9]+)',line)
        if m: cur=m.group(1); tables.setdefault(cur,(where,[])); tables[cur]=(where,[]); continue
        m=re.match(r'\s*EXPORTS\s+(\w+)',line)
        if m: cur=m.group(1); tables[cur]=(where,[]); continue
        m=re.match(r'\s*library_to_come\s+\w+,\s*(\w+)',line)
        if m: tables[m.group(1)]=(where,["nothing"]*4); continue
        m=re.match(r'\s*\.word\s+(.*)',line)
        if m and cur:
            words=[w.strip() for w in m.group(1).split(",")]
            if words==["0"]: cur=None; continue
            if words[0].startswith("0x41C"): continue
            tables[cur][1].extend(words)
for f in [R/"iop/exports.S",*sorted((R/"iop/modules").glob("*.S"))]:
    text=f.read_text()
    text=re.sub(r'#include "([^"]+)"',lambda m:(f.parent/m.group(1)).resolve().read_text() if m.group(1).endswith(".inc") and "piece.inc" not in m.group(1) else "",text)
    parse(text,f.name)
print("core:",sorted(core)); print("pieces:",{k:v[0] for k,v in pieces.items()})
# counts
image=E/"bios/SCPH-70011_BIOS_USA_200.BIN"; usage=E/f"build/usage-{image.stem}"
games={d.name:C.read(sorted(d.glob("*.tsv"))) for d in sorted((usage/"games").iterdir()) if d.is_dir() and list(d.glob("*.tsv"))}
rom=image.read_bytes(); in_rom=set()
for name,off,size in C.rom_files(rom):
    for v in C.import_hashes(rom[off:off+size]): in_rom.add(v)
recipes=tomllib.loads((E/"scripts/games.toml").read_text())
def exported(data):
    out=set(); at=data.find(struct.pack("<I",0x41C00000))
    while at>=0:
        if at%4==0 and data[at+4:at+8]==b"\0\0\0\0":
            n=data[at+12:at+20].split(b"\0")[0]
            if n.isalnum() and n.islower() or re.fullmatch(rb"[a-z0-9_]+",n or b"!"): out.add(n.decode())
        at=data.find(struct.pack("<I",0x41C00000),at+4)
    return out
rows=collections.defaultdict(lambda: collections.defaultdict(set)); total=0
for g,census in games.items():
    disc=E/"roms/discs"/recipes[g]["disc"]
    on_disc=C.disc_modules(disc)
    img=disc if disc.suffix!=".cue" else disc.parent/re.search(r'FILE "(.*)"',disc.read_text()).group(1)
    brings=collections.defaultdict(set)
    for path,contents in C.disc_files(img):
        nm=path.split("\\")[-1].split(";")[0].upper()
        if nm.endswith(".IRX"):
            for lib in exported(contents()): brings[lib].add(nm)
        elif nm.endswith(".IMG"):
            data=contents()
            for entry,off,size in (C.image_entries(data) if data[:6]==b"RESET\0" else []):
                for lib in exported(data[off:off+size]): brings[lib].add(f"{entry} of {nm}")
    owncore="loadcore" in brings
    for name,calls in census.get("bios.import",{}).items():
        lib,ver,num,h=name.split(); num=int(num)
        if not (h not in in_rom or h in on_disc): continue
        total+=1
        caller=on_disc.get(h,"a module not found among the disc's files")
        if brings.get(lib): kind="the game's own"
        else:
            t=pieces if owncore else core
            if lib not in t: kind="NOBODY: no module found on the disc exports it, and Tabula has no "+("piece" if owncore else "library")+" for it"
            else:
                fns=t[lib][1]; fn=fns[num] if num<len(fns) else "absent"
                kind=("UNWRITTEN in Tabula's "+("piece" if owncore else "core")) if fn in("not_written","absent") else "written in Tabula's "+("piece" if owncore else "core")
        rows[kind][(lib,num)].add((g,caller))
print("rows:",total)
for kind,d in sorted(rows.items()):
    print("==",kind,":",len(d),"exports")
    if kind.startswith(("UNW","NOB")):
        bylib=collections.defaultdict(lambda:[set(),set(),set()])
        for (lib,num),s_ in d.items():
            bylib[lib][0].add(num); bylib[lib][1]|={g for g,_ in s_}; bylib[lib][2]|={c for _,c in s_}
        for lib,(nums,gs,cs) in sorted(bylib.items()):
            print(f"   {lib}: exports {sorted(nums)}; games {sorted(gs)}; callers {sorted(cs)[:6]}")
    else:
        libs=collections.Counter(lib for lib,_ in d); print("   ",dict(libs))
for want in sys.argv[1:]:
    lib,_,nums=want.partition(":"); nums={int(n) for n in nums.split(",")} if nums else None
    for kind,d in sorted(rows.items()):
        for (l,n),s_ in sorted(d.items()):
            if l==lib and (nums is None or n in nums):
                print(f"{l} {n}: {kind}: "+"; ".join(sorted({f'{g} [{c}]' for g,c in s_}))[:400])
