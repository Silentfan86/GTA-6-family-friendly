# Erzeugt src/missionen.h aus ViceHooks menu/storylist.h (Knoten) und menu/landmarks.h (Startpunkte)
import re,sys
v=sys.argv[1]; s=open(v+'/menu/storylist.h',encoding='utf-8').read(); l=open(v+'/menu/landmarks.h',encoding='utf-8').read()
st=re.findall(r'\{(0x[0-9A-F]+), "((?:[^"\\]|\\.)*)", "[^"]*", "[^"]*", -?\d+, -?\d+, \w+\}',s)
lm=re.findall(r'\{"((?:[^"\\]|\\.)*)", (-?[\d.]+f), (-?[\d.]+f), (-?[\d.]+f)\}',l)
o=[];k=set()
for node,t in st:
    if not t: continue
    for n,x,y,z in lm:
        if n==t or re.fullmatch(re.escape(t)+r' \d+',n) and n not in {a for _,a in st}: o.append((node,t,x,y,z)); k.add(node)
print('// Erzeugt von missionen.py aus ViceHooks menu/storylist.h und menu/landmarks.h (MIT): nicht von Hand aendern.\n#pragma once\n#include <cstdint>\nstruct Start { uint32_t knoten; const char* titel; float x, y, z; };\ninline constexpr Start kStarts[] = {')
for r in o: print('    {%s, "%s", %s, %s, %s},'%r)
print('};')
v2=re.findall(r'\{(0x[0-9A-F]+), "((?:[^"\\]|\\.)*)", "[^"]*", "([^"]*)", -?\d+, -?\d+, (\w+)\}',s)
print('// Missionen ohne bekannten Startort, die nicht von selbst starten: Ihr Ort laesst sich im Spiel lernen')
print('struct OhneOrt { uint32_t knoten; const char* titel; };\ninline constexpr OhneOrt kOhneOrt[] = {')
for n,t,art,selbst in v2:
    if n not in k and selbst=='false' and art!='Task': print('    {%s, "%s"},'%(n,t))
print('};')
print(len(o),'Startpunkte,',len(k),'von',len(st),'Knoten',file=sys.stderr)
