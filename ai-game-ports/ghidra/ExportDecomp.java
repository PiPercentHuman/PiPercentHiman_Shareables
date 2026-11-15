// Decompile the functions at the given addresses, plus every function they call
// inside the program (not imports), and write each one as C to <outdir>/<addr>.c.
// Also writes <outdir>/calls.json: which function calls which.
// Args: <outdir> <hexaddr> [<hexaddr> ...]
//@category Export
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import java.io.File;
import java.io.PrintWriter;
import java.util.*;

public class ExportDecomp extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File out = new File(args[0]);
        out.mkdirs();
        DecompInterface dec = new DecompInterface();
        dec.openProgram(currentProgram);

        Deque<Function> todo = new ArrayDeque<>();
        for (int i = 1; i < args.length; i++) {
            Function f = getFunctionAt(toAddr(args[i]));
            if (f == null) {
                // never called in the stripped build (inlined everywhere at -O2): Ghidra's auto-analysis skips
                // unreferenced code, so mark it as a function by hand, as a porter would on finding it
                disassemble(toAddr(args[i]));
                f = createFunction(toAddr(args[i]), null);
                println("created function at " + args[i]);
            }
            if (f == null) throw new Exception("no function at " + args[i]);
            todo.add(f);
        }
        Set<String> done = new HashSet<>();
        StringBuilder calls = new StringBuilder("{\n");
        while (!todo.isEmpty()) {
            Function f = todo.poll();
            String key = f.getEntryPoint().toString();
            if (!done.add(key)) continue;
            DecompileResults r = dec.decompileFunction(f, 300, monitor);
            if (!r.decompileCompleted())
                throw new Exception("decompile failed at " + key + ": " + r.getErrorMessage());
            try (PrintWriter w = new PrintWriter(new File(out, key + ".c"))) {
                w.print(r.getDecompiledFunction().getC());
            }
            List<String> callees = new ArrayList<>();
            for (Function c : f.getCalledFunctions(monitor)) {
                callees.add("\"" + c.getName() + "@" + c.getEntryPoint() + "\"");
                if (!c.isExternal() && !c.isThunk()) todo.add(c);
            }
            calls.append("  \"").append(f.getName()).append("@").append(key).append("\": [")
                 .append(String.join(", ", callees)).append("],\n");
            println("wrote " + key + " " + f.getName());
        }
        String js = calls.toString().replaceAll(",\n$", "\n") + "}\n";
        try (PrintWriter w = new PrintWriter(new File(out, "calls.json"))) { w.print(js); }
    }
}
