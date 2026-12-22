// ExportDecomp.java: Ghidra headless post-script. Writes every function's decompiled C (one file per 64 KB of
// address space) and a function index (address, size, name, calls) to the directory given as the first argument.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;
import java.util.*;

public class ExportDecomp extends GhidraScript {
    @Override
    public void run() throws Exception {
        String outDir = getScriptArgs().length > 0 ? getScriptArgs()[0] : "/tmp/decomp";
        new File(outDir).mkdirs();
        DecompInterface di = new DecompInterface();
        DecompileOptions opt = new DecompileOptions();
        di.setOptions(opt);
        di.toggleCCode(true); di.toggleSyntaxTree(false);
        di.openProgram(currentProgram);
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        PrintWriter idx = new PrintWriter(new FileWriter(outDir + "/functions.tsv"));
        idx.println("addr\tsize\tname\tcallees\tdecompiled");
        Map<Long, PrintWriter> files = new HashMap<>();
        int n = 0, ok = 0;
        while (it.hasNext() && !monitor.isCancelled()) {
            Function f = it.next();
            long a = f.getEntryPoint().getOffset();
            long size = f.getBody().getNumAddresses();
            StringBuilder cs = new StringBuilder();
            for (Function c : f.getCalledFunctions(monitor)) { if (cs.length() > 0) cs.append(','); cs.append(String.format("%06X", c.getEntryPoint().getOffset())); }
            DecompileResults r = di.decompileFunction(f, 60, monitor);
            String code = (r != null && r.decompileCompleted() && r.getDecompiledFunction() != null) ? r.getDecompiledFunction().getC() : null;
            n++; if (code != null) ok++;
            idx.printf("%06X\t%d\t%s\t%s\t%d%n", a, size, f.getName(), cs, code != null ? 1 : 0);
            long bucket = a >> 16;
            PrintWriter w = files.get(bucket);
            if (w == null) { w = new PrintWriter(new FileWriter(String.format("%s/fn_%04X.c", outDir, bucket))); files.put(bucket, w); }
            w.printf("/* %06X size %d */%n", a, size);
            w.println(code != null ? code : "/* decompilation failed: " + (r != null ? r.getErrorMessage() : "null") + " */");
            if (n % 500 == 0) println("decompiled " + n + " (" + ok + " ok)");
        }
        for (PrintWriter w : files.values()) w.close();
        idx.close(); di.dispose();
        println("done: " + n + " functions, " + ok + " decompiled");
    }
}
