"""Emulador GBA minimo (Unicorn) solo para probar Cristales del Cielo: ROM, IWRAM/EWRAM/VRAM, VCOUNT, teclas, DMA3 y SRAM."""
import sys
from unicorn import *
from unicorn.arm_const import *
from PIL import Image

class GBA:
    def __init__(s, rom, sram=None):
        s.mu = Uc(UC_ARCH_ARM, UC_MODE_ARM)
        mu = s.mu
        mu.mem_map(0x08000000, 0x02000000); mu.mem_write(0x08000000, open(rom,'rb').read())
        mu.mem_map(0x02000000, 0x40000); mu.mem_map(0x03000000, 0x8000)
        mu.mem_map(0x06000000, 0x20000); mu.mem_map(0x04000000, 0x1000)
        mu.mem_map(0x05000000, 0x400); mu.mem_map(0x07000000, 0x400)  # paleta y OAM (sprites OBJ)
        mu.mem_map(0x0E000000, 0x10000)
        if sram: mu.mem_write(0x0E000000, sram)
        s.keys = 0; s.frames = 0; s.vc = 0; s.insn = 0
        s.frame_cb = None
        mu.hook_add(UC_HOOK_MEM_READ, s.on_read, begin=0x04000000, end=0x04000FFF)
        mu.hook_add(UC_HOOK_MEM_WRITE, s.on_write, begin=0x04000000, end=0x04000FFF)
        mu.hook_add(UC_HOOK_CODE, s.on_code)
        s.pending = 0; s.keyfn=None; s.stop_at=1<<60; s.skip = 0; s.flips = 0; s.flip_insn = []
    def on_code(s, mu, addr, size, ud):
        s.insn += 1
    def on_read(s, mu, access, addr, size, val, ud):
        if addr == 0x04000006:  # VCOUNT: avanza segun instrucciones ejecutadas
            s.skip += 4000; s.vc = ((s.insn+s.skip) // 200) % 228
            mu.mem_write(addr, s.vc.to_bytes(2,'little'))
            if s.vc == 160 and s.last_vc != 160: s.vblank()
            s.last_vc = s.vc
        elif addr == 0x04000130:
            mu.mem_write(addr, ((~s.keys) & 0x3FF).to_bytes(2,'little'))
    last_vc = 0
    def vblank(s):
        s.frames += 1
        if s.frame_cb and s.frame_cb(s): s.mu.emu_stop()
    def on_write(s, mu, access, addr, size, val, ud):
        if addr == 0x040000DC and size == 4 and (val & 0x80000000):  # DMA3
            s.flips += 1; s.flip_insn.append(s.insn)
            if s.keyfn: s.keys = s.keyfn(s.flips)
            if s.flips >= s.stop_at: mu.emu_stop()
            src = int.from_bytes(mu.mem_read(0x040000D4,4),'little'); dst = int.from_bytes(mu.mem_read(0x040000D8,4),'little')
            n = (val & 0xFFFF) or 0x10000
            mu.mem_write(dst, bytes(mu.mem_read(src, n*4 if val & (1<<26) else n*2)))
    def run(s, until_frame, keyfn=None):
        """Ejecuta hasta llegar al frame `until_frame`; keyfn(frame)->mascara de teclas."""
        mu = s.mu
        def cb(g):
            if keyfn: g.keys = keyfn(g.frames)
            return g.frames >= until_frame
        s.frame_cb = cb
        pc = s.pc if hasattr(s,'pc') else 0x08000000
        while s.frames < until_frame:
            try: mu.emu_start(pc, 0x0FFFFFF0)
            except UcError as e:
                print('UcError', e, hex(mu.reg_read(UC_ARM_REG_PC))); return False
            pc = mu.reg_read(UC_ARM_REG_PC)
            if mu.reg_read(UC_ARM_REG_CPSR) & 0x20: pc |= 1
            s.pc = pc
        return True
    def shot(s, path):
        d = bytes(s.mu.mem_read(0x06000000, 240*160*2))
        im = Image.new('RGB', (240,160))
        px = im.load()
        for y in range(160):
            for x in range(240):
                v = d[(y*240+x)*2] | (d[(y*240+x)*2+1] << 8)
                px[x,y] = ((v&31)<<3, ((v>>5)&31)<<3, ((v>>10)&31)<<3)
        im.resize((480,320), Image.NEAREST).save(path)
    def sram(s): return bytes(s.mu.mem_read(0x0E000000, 256))

def run_flips(g, n, keyfn=None):
    g.keyfn = keyfn; g.stop_at = n
    from unicorn.arm_const import UC_ARM_REG_PC, UC_ARM_REG_CPSR
    pc = getattr(g,'pc',0x08000000)
    while g.flips < n:
        try: g.mu.emu_start(pc, 0x0FFFFFF0)
        except Exception as e: print('ERR', e, hex(g.mu.reg_read(UC_ARM_REG_PC))); return False
        pc = g.mu.reg_read(UC_ARM_REG_PC)
        if g.mu.reg_read(UC_ARM_REG_CPSR) & 0x20: pc |= 1
        g.pc = pc
    return True
GBA.run_flips = run_flips
