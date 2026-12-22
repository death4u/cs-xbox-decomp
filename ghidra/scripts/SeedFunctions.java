// SeedFunctions.java: label the kernel import slots, disassemble and create functions at the seed addresses
// (args: seeds file, kernel imports tsv), then run auto-analysis again.
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.listing.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;

public class SeedFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        AddressSpace sp = currentProgram.getAddressFactory().getDefaultAddressSpace();
        for (String l : Files.readAllLines(Paths.get(a[1]))) {
            String[] f = l.split("\t"); if (f.length < 3) continue;
            Address ad = sp.getAddress(Long.parseLong(f[0], 16));
            createLabel(ad, "__imp_" + f[2], true, SourceType.IMPORTED);
            try { clearListing(ad, ad.add(3)); createDWord(ad); } catch (Exception e) { }
        }
        int made = 0, n = 0;
        for (String l : Files.readAllLines(Paths.get(a[0]))) {
            if (l.isEmpty()) continue;
            Address ad = sp.getAddress(Long.parseLong(l.trim(), 16));
            n++;
            if (getFunctionAt(ad) != null) continue;
            if (getInstructionAt(ad) == null && getDataAt(ad) == null) { DisassembleCommand dc = new DisassembleCommand(ad, null, true); dc.applyTo(currentProgram, monitor); }
            if (getInstructionAt(ad) != null && createFunction(ad, null) != null) made++;
            if (n % 1000 == 0) println("seeds " + n + ", functions made " + made);
        }
        println("seeds " + n + ", functions made " + made);
        analyzeAll(currentProgram);
        println("functions now: " + currentProgram.getFunctionManager().getFunctionCount());
    }
}
