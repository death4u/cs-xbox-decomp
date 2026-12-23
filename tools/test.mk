# test.mk: incremental build of the flat test image (tools/build_test.sh)
SRC := $(shell find src -name '*.c' ! -path 'src/platform/*')
INC := $(shell find src -type d ! -path 'src/platform*' | sed 's/^/-I/')
OBJ := $(foreach s,$(SRC),build/t/$(subst /,_,$(s)).o)
LDS := $(wildcard src/test/*.ld)
# calls stay calls: the tests intercept them by symbol, so nothing may be inlined, cloned, merged or analysed across functions
CF := -m32 -O2 -DXREAL_X87 -DDECOMP_TEST -fno-pic -ffreestanding -fno-builtin -fno-stack-protector -Werror=int-conversion -Werror=implicit-function-declaration -fexcess-precision=standard -fno-strict-aliasing -fwrapv \
 -fno-inline-functions -fno-inline-small-functions -fno-inline-functions-called-once -fno-ipa-cp -fno-ipa-sra -fno-ipa-ra -fno-ipa-icf \
 -fno-ipa-pure-const -fno-ipa-modref -fno-ipa-reference -fno-ipa-vrp -fno-ipa-bit-cp -fno-partial-inlining
build/decomp.elf: $(OBJ) $(LDS)
	ld -m elf_i386 -N -Ttext=0x10000000 -e 0 --no-warn-rwx-segments -o $@ $(OBJ) $(LDS)
define rule
build/t/$(subst /,_,$(1)).o: $(1) tools/test.mk tools/fconst.pl
	gcc $$(CF) $$(INC) $(if $(findstring _c2,$(notdir $(1))),-include src/test/c2_redirect.h) -MMD -MP -MF $$(@:.o=.d) -MT $$@ -E $(1) -o $$@.i
	perl -p tools/fconst.pl $$@.i | gcc $$(CF) -fpreprocessed -x cpp-output -c - -o $$@
endef
$(foreach s,$(SRC),$(eval $(call rule,$(s))))
-include $(OBJ:.o=.d)
