# casim.c.obj's loaded sections in one map: their raw sum, and the sum with each rounded up to 4 B (the Xtensa
# .text alignment), to compare with the .flash.text output section's growth
import sys, importlib.util
spec = importlib.util.spec_from_file_location('cs', 'scripts/obj_section.py'); cs = importlib.util.module_from_spec(spec); spec.loader.exec_module(cs)
for m in sys.argv[1:]:
    d = cs.loaded(m)
    c = {k: v for k, v in d.items() if k[1].endswith('(casim.c.obj)')}
    t = {k: v for k, v in c.items() if k[0].startswith('.text') or k[0].startswith('.literal')}
    print(m, 'raw', sum(c.values()), 'text+literal raw', sum(t.values()), 'rounded to 4', sum((v + 3) // 4 * 4 for v in t.values()))
