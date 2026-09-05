# Ghidra / GhidraMCP notes

## The naming gate

The GhidraMCP fork in ~/GitHub/ghidra-mcp (com.xebyte 5.12.0) enforces its home project's
convention on every global write: `checkGlobalNameQuality()` rejects any name not starting
with `g_` and carrying a Win32 Hungarian type prefix. SIMCITY.PRG is a 1990 Atari ST binary
and the database is full of `sim_map`, `map_col_ptrs`, `aes_pblock`, `heli_dx` - the rule does
not belong here.

Two independent ways off it, both needing one action in the Ghidra GUI:

1. **Edit > Tool Options > GhidraMCP**, untick strict naming enforcement.
   `renameDataAtAddress()` only returns the rejection `if
   (NamingPolicy.getInstance().isStrictNamingEnforcement())`; otherwise it records a warning
   and does the rename. Changing a tool option also re-runs
   `refreshNamingPolicyFromOptions()`, so this loads the config file below at the same time.

2. **GhidraMCP menu > Stop Server, then Start Server** (with the project open).
   `startServer()` calls `refreshNamingPolicyFromOptions()`, which reads
   `.ghidra-mcp/conventions.json` from the project root. `"global_naming": {"validate": false}`
   turns off the g_ check, the Hungarian-prefix check and the descriptor-length check.

Restarting Ghidra is the one thing that does NOT work: the refresh runs at plugin/server
start, and the config it reads depends on the project already being resolvable then.

`conventions.json` here is the master copy. It is deployed to `SimCity.rep/.ghidra-mcp/`
(the Ghidra project directory, which is not committed) and to `.ghidra-mcp/` at the repo root,
because `ProjectLocator.getProjectDir()` is the `.rep` directory but the loader's "project
root" is worth covering both ways.
