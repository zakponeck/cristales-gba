#!/usr/bin/env python3
"""Prueba de humo: arranca la ROM en un emulador minimo (Unicorn) y recorre
titulo -> partida nueva -> pueblo -> posada (guardar) -> campo -> batalla -> Continuar.
Uso: python3 tools/smoke.py [rom] [game.elf]   (necesita: pip install unicorn pillow)"""
import sys, os, subprocess
sys.path.insert(0, os.path.dirname(__file__))
from gba_emu import GBA
A,B,R,L,U,D,SEL,START = 1,2,16,32,64,128,4,8
rom = sys.argv[1] if len(sys.argv)>1 else 'Cristales-del-Cielo.gba'
elf = sys.argv[2] if len(sys.argv)>2 else 'game.elf'
nm = subprocess.run(['llvm-nm',elf] if subprocess.run(['which','llvm-nm'],capture_output=True).returncode==0 else ['llvm-nm-18',elf],capture_output=True,text=True).stdout
S = {l.split()[2]:int(l.split()[0],16) for l in nm.splitlines() if len(l.split())==3}
class T:
    def __init__(s, sram=None): s.g=GBA(rom,sram); s.plan=[]; s.n=0
    def peek(s,k): return int.from_bytes(s.g.mu.mem_read(S[k],4),'little',signed=True)
    def poke(s,k,v): s.g.mu.mem_write(S[k],int(v).to_bytes(4,'little',signed=True))
    def go(s,n,keys=0):
        if keys: s.plan.append((s.n,s.n+n,keys))
        s.n+=n
        ok=s.g.run_flips(s.n,lambda f: sum(m for a,b,m in s.plan if a<=f<b) and __import__('functools').reduce(lambda x,y:x|y,[m for a,b,m in s.plan if a<=f<b],0))
        assert ok, 'el emulador fallo (instruccion invalida / memoria)'
    def tap(s,k,w=6): s.plan.append((s.n,s.n+2,k)); s.go(2+w)
def setp(t,x,y,f=1):
    for k,v in (('ptx',x),('pty',y),('ppx',x*16),('ppy',y*16),('mvl',0),('face',f)): t.poke(k,v)
def check(c,msg):
    print(('OK   ' if c else 'FALLA'),msg)
    if not c: sys.exit(1)
t=T(); t.go(20); t.tap(A,10); t.tap(A,10); t.tap(A,30); t.go(30)
check(t.peek('mapid')==0 and t.peek('gold')==120,'partida nueva en el pueblo con 120 G')
# posada: la puerta debe ser alcanzable y permitir guardar
setp(t,7,12,0); t.go(3); t.go(14,U); t.go(80)
check(t.peek('mapid')==6,'la puerta de la posada lleva al interior')
t.go(40,U); t.go(4); t.tap(A,8)
t.tap(D,4); t.tap(A,10); t.tap(A,10); t.tap(B,10)
sram=t.g.sram(); check(bytes(sram[:4])==b'CCG8','la posada guarda la partida (formato CCG8)')
# v1.8.0: jardin -> cafe -> jardin -> pasarela
t.poke('mapid',12); setp(t,10,9,1); t.go(3); t.go(20,D); t.go(40); t.tap(A,10)
check(t.peek('mapid')==10,'el Jardin Aurora lleva al Cafe Cristal')
setp(t,7,8,1); t.go(3); t.go(20,D); t.go(40)
check(t.peek('mapid')==12,'salir del cafe vuelve al jardin')
setp(t,18,10,1); t.go(3); t.go(20,D); t.go(40); t.tap(A,10)
check(t.peek('mapid')==11,'el jardin lleva a la Pasarela Prisma')
# campo: encuentro aleatorio en la hierba
t.poke('mapid',1); setp(t,9,1,3); t.go(3)
bat=False
for _ in range(120):
    t.go(20,R); t.go(20,L)
    if t.peek('musicmode')==1: bat=True; break
check(bat,'la hierba del campo provoca batallas')
check(t.peek('battles')>=1,'contador de batallas en SRAM')
# Continuar desde la SRAM guardada
u=T(sram=bytes(sram)); u.go(10); u.tap(D,4); u.tap(A,10); u.go(40)
check(u.peek('gold')==120,'Continuar carga la partida guardada')
# coste por frame (regresion de rendimiento): menos de 400k instrucciones por flip en el pueblo
t2=T(); t2.go(20); t2.tap(A,10); t2.tap(A,10); t2.tap(A,30); t2.go(60)
fi=t2.g.flip_insn; d=[b-a for a,b in zip(fi,fi[1:])][-30:]
avg=sum(d)//len(d); check(avg<400000,f'rendimiento del pueblo: {avg} instrucciones por frame (limite 400000)')
# capitulo 2: bosque este provoca batallas con enemigos nuevos
t3=T(); t3.go(20); t3.tap(A,10); t3.tap(A,10); t3.tap(A,30); t3.go(20)
t3.poke('bossdone',1); t3.poke('mapid',3); setp(t3,8,1,3); t3.go(3)
bat=False
for _ in range(160):
    t3.go(20,R); t3.go(20,L)
    if t3.peek('musicmode')==1: bat=True; break
check(bat,'la hierba del Bosque Este provoca batallas (capitulo 2)')
t4=T(); t4.go(20); t4.tap(A,10); t4.tap(A,10); t4.tap(A,30); t4.go(20)
t4.poke('bossdone',1); t4.poke('boss2done',1); t4.poke('mapid',5); setp(t4,9,1,3); t4.go(3)
bat=False
for _ in range(160):
    t4.go(20,R); t4.go(20,L)
    if t4.peek('musicmode')==1: bat=True; break
check(bat,'la hierba del Desierto Sol provoca batallas (capitulo 3)')

# capitulos 4-8: portal del desierto -> Lago Luna, batallas cap 4 y cap 8 final
t5=T(); t5.go(20); t5.tap(A,10); t5.tap(A,10); t5.tap(A,30); t5.go(20)
t5.poke('boss3done',1); t5.poke('mapid',5); setp(t5,27,9,3); t5.go(3); t5.go(30,R); t5.go(40); t5.tap(A,10)
check(t5.peek('mapid')==13,'el portal este del Desierto lleva al Lago Luna (capitulo 4)')
setp(t5,5,2,3); t5.go(3)
bat=False
for _ in range(160):
    t5.go(20,R); t5.go(20,L)
    if t5.peek('musicmode')==1: bat=True; break
check(bat,'la hierba del Lago Luna provoca batallas (capitulo 4)')
t6=T(); t6.go(20); t6.tap(A,10); t6.tap(A,10); t6.tap(A,30); t6.go(20)
t6.poke('mapid',17); setp(t6,5,2,3); t6.go(3)
bat=False
for _ in range(160):
    t6.go(20,R); t6.go(20,L)
    if t6.peek('musicmode')==1: bat=True; break
check(bat,'el Santuario Final provoca batallas (capitulo 8 final)')
# v2.1.0 archipielago: formacion con Izan, diario -> rutas -> Isla Coral, batalla en la isla
t7=T(); t7.go(20); t7.tap(A,10); t7.tap(A,10); t7.tap(A,30); t7.go(20)
t7.poke('res_joined',1); t7.tap(START,10); t7.tap(SEL,10); t7.tap(B,10)
check(t7.peek('hero_id')==4,'formacion: Izan entra como activo (4 de 6)')
t7.poke('bossdone',1); t7.tap(SEL,10); t7.tap(R,6); t7.tap(R,6); t7.tap(A,10); t7.tap(A,10); t7.go(20)
check(t7.peek('mapid')==18,'diario/rutas: zarpar a Isla Coral')
setp(t7,13,4,3); t7.go(3)
bat=False
for _ in range(160):
    t7.go(20,R); t7.go(20,L)
    if t7.peek('musicmode')==1: bat=True; break
check(bat,'la hierba de Isla Coral provoca batallas')
print('Todo bien')
