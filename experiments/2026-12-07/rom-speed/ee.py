"""How fast the EE reads the BIOS ROM, asked of a console with ps2mcp's `measure`: 64 loads between
two readings of the clock, of one address or of 64 a cache line apart, through KSEG1 and KSEG0,
from the ROM and from main memory, five times each. Reads only. Run with ps2mcp's Python, from
an empty folder: `PS2MCP_TARGET=<address> python - < ee.py`. results.txt has what an SCPH-30001 gave on 2026-12-07."""
import asyncio, json
from ps2mcp import server
import os
server.configure(os.environ["PS2MCP_TARGET"], ".", "none")  # The console's address
async def main():
    st = await server.status()
    print(json.dumps({k: st[k] for k in st if k in ("target", "kind", "identity", "program", "version")}, default=str)[:400])
    def same(address, n=64, width=4):
        return [{"op": "time"}, {"op": "repeat", "count": n, "steps": [{"op": "read", "address": address, "width": width}]}, {"op": "time"}]
    def walk(base, n=64, stride=64):
        return [{"op": "time"}] + [{"op": "read", "address": base + i * stride, "width": 4} for i in range(n)] + [{"op": "time"}]
    cases = {
        "ram kseg1 same": same(0xA1F00000), "rom kseg1 same": same(0xBFC40000),
        "ram kseg0 same": same(0x81F00000), "rom kseg0 same": same(0x9FC40000),
        "rom kseg1 same w1": same(0xBFC40000, width=1), "ram kseg1 same w1": same(0xA1F00000, width=1),
        "rom kseg1 same w8": same(0xBFC40000, width=8), "ram kseg1 same w8": same(0xA1F00000, width=8),
        "ram kseg0 walk": walk(0x81E00000), "rom kseg0 walk": walk(0x9FC80000),
        "ram kseg1 walk": walk(0xA1E00000), "rom kseg1 walk": walk(0xBFC80000),
    }
    for name, steps in cases.items():
        r = await server.measure(steps, interrupts_off=True, note="Tabula: how fast the EE reads the ROM", processor="ee", count=5)
        spans = []
        for run in r["runs"]:
            res = run["results"]
            if run.get("failed"): spans.append("FAILED " + run["failed"]); continue
            t0, t1 = res[0], res[-1]
            def v(x):
                if isinstance(x, dict):
                    x = next(x[k] for k in ("value", "result", "time", "cycles") if k in x) if any(k in x for k in ("value", "result", "time", "cycles")) else list(x.values())[-1]
                return int(x, 0) if isinstance(x, str) else x
            if name == "ram kseg1 same" and run is r["runs"][0]: print("raw:", json.dumps(res, default=str)[:300])
            spans.append((v(t1) - v(t0)) & 0xFFFFFFFF)
        print(f"{name:20} {spans}")
    print("sample result:", json.dumps(r["runs"][0]["results"][:3], default=str)[:300])
asyncio.run(main())
