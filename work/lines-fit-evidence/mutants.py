import sys
M={
'M1 fit_slot swaps Y and Z': ("l == &comp.y ? 1 : l == &comp.z ? 2", "l == &comp.y ? 2 : l == &comp.z ? 1"),
'M2 screen_lines_fit asks for Y Z T only': ("return lines_fit(c, ui, f, out, 15);", "return lines_fit(c, ui, f, out, 14);"),
'M3 drawn counts every line asked': ("if ((want >> i & 1) && out[i].scale != 0) drawn |= 1 << i;", "if (want >> i & 1) drawn |= 1 << i;"),
'M4 no clearing before the render': ("if (want >> i & 1) out[i].scale = out[i].cells = 0, out[i].text[0] = '\\0';", "(void)0;"),
'M5 fit_want ignored for slot 0 test (bit of Y)': ("if (w >= 0 && (fit_want >> w & 1)) {", "if (w >= 0 && (fit_want >> (w ^ 1) & 1) && w < 2) {"),
'M6 T never matched': ("l == &comp.t ? 3 : -1", "-1"),
}
name=sys.argv[1]
a,b=M[name] if name in M else (None,None)
if name=='list': print('\n'.join(M)); sys.exit()
s=open('firmware/screen.c').read(); assert s.count(a)==1, name
open('firmware/screen.c','w').write(s.replace(a,b))
