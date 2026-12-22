// FuncStrings.java: every string each function references (directly or through a pointer), as
// "<function addr>\t<string addr>\t<text>" lines in the file given as the first argument.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.address.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.scalar.Scalar;
import java.io.*;

public class FuncStrings extends GhidraScript {
    String readStr(Address a) {
        try { Memory m = currentProgram.getMemory(); StringBuilder sb = new StringBuilder();
            for (int i = 0; i < 300; i++) { byte b = m.getByte(a.add(i)); if (b == 0) break; if (b < 9 || (b & 0xFF) > 126) return null; sb.append((char) b); }
            return sb.length() >= 4 ? sb.toString() : null; } catch (Exception e) { return null; }
    }
    @Override
    public void run() throws Exception {
        PrintWriter w = new PrintWriter(new FileWriter(getScriptArgs()[0]));
        Listing L = currentProgram.getListing();
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            for (Instruction ins : L.getInstructions(f.getBody(), true)) {
                for (Reference r : ins.getReferencesFrom()) {
                    Address t = r.getToAddress(); if (!t.isMemoryAddress()) continue;
                    String s = readStr(t);
                    if (s != null) w.printf("%06X\t%06X\t%s%n", f.getEntryPoint().getOffset(), t.getOffset(), s.replace("\t", "\\t").replace("\n", "\\n"));
                }
                for (int op = 0; op < ins.getNumOperands(); op++) for (Object o : ins.getOpObjects(op)) if (o instanceof Scalar) {
                    long v = ((Scalar) o).getUnsignedValue(); if (v < 0x321000L || v > 0x7DF000L) continue;
                    Address t = toAddr(v); String s = readStr(t);
                    if (s != null) w.printf("%06X\t%06X\t%s%n", f.getEntryPoint().getOffset(), v, s.replace("\t", "\\t").replace("\n", "\\n"));
                }
            }
        }
        w.close();
    }
}
