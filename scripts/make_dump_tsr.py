"""Build the INT 16h key TSR with a delayed DGROUP dump to a file it opens itself.

Same installer and residency as tmp/make_keytsr.py.  The AH=00 path counts its own calls and, on the Nth
one, writes the caller's 64 KB at DS:0 (the game's DGROUP) to DGR.BIN.

The dump goes to a file the handler *creates* (INT 21h AH=3Ch with the name in its own segment), not to
stdout: our recovered printf writes to handle 1 directly, so a stdout redirect would put the game's text
in front of the dump and shift every offset.  Creating the file also means the harness needs no redirection
at all.

Layout (all offsets are .COM offsets; the image loads at CS:0100):

    0100  installer: get vector, set vector, jump over the handler
    0117  handler: count AH=00 calls; on the Nth, create+write+close DGR.BIN
    01xx  saved INT 16h vector (4 bytes), the counter byte, and the file name
    01yy  residency call (INT 21h AH=31h)
"""

import io
import sys

N = int(sys.argv[1]) if len(sys.argv) > 1 else 2
OUT = sys.argv[2] if len(sys.argv) > 2 else "tmp/DUMPTSR.COM"
# A DGROUP far-pointer slot whose target segment is dumped after DS:0, or None for DS:0 only.
SLOT = int(sys.argv[3], 0) if len(sys.argv) > 3 else None
# PRESS=1 makes AH=01 report a key as waiting, so the game advances through a menu that polls
# the keyboard before reading it.  Off by default: it changes what the game sees.
PRESS = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0
# KEYSEQ=1 makes AH=00 return a rotating key sequence instead of always Enter.
KEYSEQ = int(sys.argv[5], 0) if len(sys.argv) > 5 else 0

BASE = 0x100
code = bytearray()
labels = {}
patches = []          # (position, kind, target)


def b(hexstr):
    code.extend(bytes.fromhex(hexstr))


def label(name):
    labels[name] = BASE + len(code)


def rel8(name, at, kind="rel8"):
    patches.append((at, kind, name))


# ---- installer --------------------------------------------------------------------------
b("B81635")                       # mov ax,3516h
b("CD21")                         # int 21h              ES:BX = old INT 16h
b("891E"); rv = len(code); b("0000")
b("8C06"); rv2 = len(code); b("0000")
b("B81625")                       # mov ax,2516h
b("BA"); rh = len(code); b("0000")
b("CD21")                         # int 21h

# ---- install the INT 33h mouse hook ------------------------------------------------------
# draw_textProvidesMoreHousing tests miceButtonsStates() *before* the keyboard, so a prompt that
# wants a click can never be satisfied by keys.  This answers the mouse functions the game asks
# instead of driving a real pointer: AX=0 reports "installed, 1 button", AX=3 reports position
# plus a left button held down, AX=5 reports a left press.  Fixed position (320,150), so the
# click is deterministic and identical for both executables.
b("B83325")                       # mov ax,2533h
b("BA"); rmh = len(code); b("0000")     # mov dx,offset mhandler
b("CD21")                         # int 21h

b("E9"); rel8("residency", len(code), "rel16"); b("0000")   # jmp near

# ---- handler ----------------------------------------------------------------------------
label("handler")
# Record the caller's CS:IP before anything else.  INT pushes FLAGS, CS, IP, so at entry
# [sp]=IP and [sp+2]=CS; after `push ax` and `push bp` they are at [bp+4] and [bp+6].  Without
# this the dump says *what* the state is but not *where* the game was, so a routine that blocks
# on input can only be guessed at.  AX is saved and restored, because the AH=00/01 dispatch
# below tests it.
b("50")                           # push ax
b("55")                           # push bp
b("89E5")                         # mov bp,sp
b("8B4604")                       # mov ax,[bp+4]        caller IP
b("2EA3"); rk1 = len(code); b("0000")   # mov cs:[savedIP],ax
b("8B4606")                       # mov ax,[bp+6]        caller CS
b("2EA3"); rk2 = len(code); b("0000")   # mov cs:[savedCS],ax
# biosReadKey is `push bp / mov bp,sp / xor ah,ah / int 16h / pop bp / retf`, so the word above
# FLAGS ([bp+10]) is its saved BP.  The far return address of *its caller* is one frame higher:
# [bp+12] = IP, [bp+14] = CS.
b("8B460C")                       # mov ax,[bp+0Ch]
b("2EA3"); rk6 = len(code); b("0000")   # mov cs:[savedRet],ax
b("8B460E")                       # mov ax,[bp+0Eh]
b("2EA3"); rk7 = len(code); b("0000")   # mov cs:[savedRetCS],ax
b("5D")                           # pop bp
b("58")                           # pop ax

b("80FC00")                       # cmp ah,0
b("0F85"); rel8("not00", len(code), "rel16"); b("0000")   # jne near

# Record this read's CS:IP in a ring, so one run yields the *sequence* of callers rather than a
# single address.  A blocking loop shows up as a repeating pattern; the outermost entry is the
# routine that actually waits.  Ring slot = (ringIdx & 0x0F) * 4.
b("50")                           # push ax
b("53")                           # push bx
b("57")                           # push di
b("2EA0"); rr0 = len(code); b("0000")     # mov al,cs:[ringIdx]
b("25 0F 00")                     # and ax,000Fh    (AH is already 0: we are past `cmp ah,0`)
b("D1E0")                         # shl ax,1
b("D1E0")                         # shl ax,1   -> *4
b("89C7")                         # mov di,ax
b("2EA1"); rk4 = len(code); b("0000")     # mov ax,cs:[savedIP]
b("2E8985"); rr1 = len(code); b("0000")   # mov cs:[di+ring],ax
b("2EA1"); rk5 = len(code); b("0000")     # mov ax,cs:[savedCS]
b("2E8985"); rr2 = len(code); b("0000")   # mov cs:[di+ring+2],ax
b("5F")                           # pop di
b("5B")                           # pop bx
b("58")                           # pop ax
b("2EFE06"); rr3 = len(code); b("0000")   # inc byte ptr cs:[ringIdx]

b("2EA0"); rc = len(code); b("0000")     # mov al,cs:[counter]
b("84C0")                         # test al,al
b("74"); rel8("nodump", len(code)); b("00")
b("2EFE0E"); rc2 = len(code); b("0000")  # dec byte ptr cs:[counter]
b("75"); rel8("nodump", len(code)); b("00")

# create DGR.BIN (name lives in our own segment), then write the caller's DGROUP into it
b("50")                           # push ax
b("53")                           # push bx
b("51")                           # push cx
b("52")                           # push dx
b("56")                           # push si
b("8CDE")                         # mov si,ds   (save the caller's DS)
b("0E")                           # push cs
b("1F")                           # pop ds
b("BA"); rn = len(code); b("0000")       # mov dx,offset name
b("31C9")                         # xor cx,cx
b("B43C")                         # mov ah,3Ch  create/truncate
b("CD21")                         # int 21h     AX = handle
b("89C3")                         # mov bx,ax
b("89F2")                         # mov dx,si   (restore DGROUP into DS)
b("8EDA")                         # mov ds,dx
b("B9FFFF")                       # mov cx,0FFFFh
b("31D2")                         # xor dx,dx   -> DS:0
b("B440")                         # mov ah,40h
b("CD21")                         # int 21h

# Optionally append a second 0FFFFh-byte block: the segment named by the far pointer held at
# DGROUP:SLOT.  This is the same two-block layout scripts/dump_extra_segment.py uses (its output
# is 131,070 bytes = 2 x 0FFFFh), which is what makes the pointer-reachable game state - the
# GUnits table, Entities - comparable: that state lives outside DS:0, so a DS:0-only dump cannot
# see it.  Each executable passes its own slot, because the two DGROUP layouts differ.
if SLOT is not None:
    b("A1"); rslot = len(code); b("0000")          # mov ax,[SLOT]      offset
    b("8B16"); rslot2 = len(code); b("0000")       # mov dx,[SLOT+2]    segment
    b("50")                                        # push ax
    b("8EDA")                                      # mov ds,dx
    b("89C2")                                      # mov dx,ax
    b("B9FFFF")                                    # mov cx,0FFFFh
    b("B440")                                      # mov ah,40h
    b("CD21")                                      # int 21h
    b("58")                                        # pop ax
    b("8EDE")                                      # mov ds,si   (back to the caller's DGROUP)

# Append the recorded CS:IP as a 4-byte tail, so the caller's address travels with the dump.
b("0E")                           # push cs
b("1F")                           # pop ds      -> our own segment
b("BA"); rk3 = len(code); b("0000")     # mov dx,offset savedIP
b("B94900")                       # mov cx,73
b("B440")                         # mov ah,40h
b("CD21")                         # int 21h
b("8EDE")                         # mov ds,si   (back to the caller's DGROUP)

b("B43E")                         # mov ah,3Eh  close
b("CD21")                         # int 21h
b("5E")                           # pop si
b("5A")                           # pop dx
b("59")                           # pop cx
b("5B")                           # pop bx
b("58")                           # pop ax

label("nodump")
# ENTER as the BIOS reports it: AL=0Dh (CR) and AH=1Ch (the Enter scan code).  This was 0D0Dh,
# whose wrong scan code meant draw_textProvidesMoreHousing never accepted it - it tests for
# 1C0Dh or 11Bh - so the demo could never be exited and the game never got past its intro.
b("B80D1C")                       # mov ax,1C0Dh        ENTER
b("CF")                           # iret

if KEYSEQ:
    # Return a *sequence* of keys rather than always Enter, so a loop waiting for a key that is
    # not Enter (a menu hotkey, an arrow) still gets one.  Deterministic and identical for both
    # executables, so the differential input stays valid.  Reached from the dump path too, which
    # falls through here.
    b("53")                                        # push bx
    b("2EA0"); rq1 = len(code); b("0000")          # mov al,cs:[keyIdx]
    b("30E4")                                      # xor ah,ah
    b("2407")                                      # and al,7      (8 entries)
    b("89C3")                                      # mov bx,ax
    b("D1E3")                                      # shl bx,1
    b("2E8B87"); rq2 = len(code); b("0000")        # mov ax,cs:[bx+keyTable]
    b("2EFE06"); rq3 = len(code); b("0000")        # inc byte ptr cs:[keyIdx]
    b("5B")                                        # pop bx
    b("CF")                                        # iret

label("not00")
b("80FC01")                       # cmp ah,1
b("75"); rel8("chain", len(code)); b("00")
if PRESS:
    # Report a key as waiting, so a game that polls AH=01 before reading AH=00 makes progress.
    # ZF must be clear ("key available"); `mov ax,imm` does not touch flags and `cmp ah,1` left
    # ZF=1, hence the explicit `or ax,ax` - AX is 1C0Dh, the Enter scan code and ASCII.
    b("B80D1C")                   # mov ax,1C0Dh       ENTER (AH=scan 1Ch, AL=0Dh)
    b("0BC0")                     # or ax,ax           ZF=0 -> key available
    b("CF")                       # iret
else:
    b("31C0")                     # xor ax,ax           no key waiting (ZF=1)
    b("CF")                       # iret

label("chain")
b("2EFF2E"); rv3 = len(code); b("0000")

# ---- INT 33h handler ---------------------------------------------------------------------
label("mhandler")
b("3D0000")                       # cmp ax,0
b("74"); rel8("m_reset", len(code)); b("00")
b("3D0300")                       # cmp ax,3
b("74"); rel8("m_getpos", len(code)); b("00")
b("3D0500")                       # cmp ax,5
b("74"); rel8("m_getpress", len(code)); b("00")
b("CF")                           # iret          (everything else: no-op)

label("m_reset")
b("B8FFFF")                       # mov ax,0FFFFh (a driver is present)
b("BB0100")                       # mov bx,1      (one button)
b("CF")                           # iret

label("m_getpos")
b("BB0100")                       # mov bx,1      (left button held)
b("B94001")                       # mov cx,320
b("BA9600")                       # mov dx,150
b("CF")                           # iret

label("m_getpress")
b("B80100")                       # mov ax,1      (left button pressed)
b("BB0100")                       # mov bx,1
b("B94001")                       # mov cx,320
b("BA9600")                       # mov dx,150
b("CF")                           # iret

# ---- resident data ----------------------------------------------------------------------
label("vec")
b("00000000")
label("savedIP")
b("0000")
label("savedCS")
b("0000")
label("savedRet")
b("0000")
label("savedRetCS")
b("0000")
label("ringIdx")
b("00")
label("ring")
b("00" * 64)
label("keyIdx")
b("00")
label("keyTable")
# Enter, Space, Up, Down, Left, Right, 'Y', 'N'  (BIOS AH=scan, AL=ascii)
b("0D1C 2039 0048 0050 004B 004D 1559 314E".replace(" ", ""))
label("counter")
code.append(N)
label("name")
b("44 47 52 2E 42 49 4E 00".replace(" ", ""))   # "DGR.BIN",0

label("residency")
b("B80031")                       # mov ax,3100h
b("BA"); rp = len(code); b("0000")
b("CD21")                         # int 21h

image = bytearray(code)


def put16(pos, value):
    image[pos] = value & 0xFF
    image[pos + 1] = (value >> 8) & 0xFF


put16(rv, labels["vec"])
put16(rv2, labels["vec"] + 2)
put16(rh, labels["handler"])
put16(rc, labels["counter"])
put16(rc2, labels["counter"])
put16(rv3, labels["vec"])
put16(rmh, labels["mhandler"])
put16(rn, labels["name"])
put16(rk1, labels["savedIP"])
put16(rk2, labels["savedCS"])
put16(rk3, labels["savedIP"])
put16(rk4, labels["savedIP"])
put16(rk5, labels["savedCS"])
put16(rk6, labels["savedRet"])
put16(rk7, labels["savedRetCS"])
put16(rr0, labels["ringIdx"])
put16(rr1, labels["ring"])
put16(rr2, labels["ring"] + 2)
put16(rr3, labels["ringIdx"])
if KEYSEQ:
    put16(rq1, labels["keyIdx"])
    put16(rq2, labels["keyTable"])
    put16(rq3, labels["keyIdx"])
if SLOT is not None:
    put16(rslot, SLOT)
    put16(rslot2, SLOT + 2)

for pos, kind, target in patches:
    if kind == "rel16":
        # disp is relative to the end of the 3-byte instruction
        disp = labels[target] - (BASE + pos + 2)
        assert -32768 <= disp <= 32767, (target, disp)
        image[pos] = disp & 0xFF
        image[pos + 1] = (disp >> 8) & 0xFF
        continue
    disp = labels[target] - (BASE + pos + 1)
    assert -128 <= disp <= 127, (target, disp)
    image[pos] = disp & 0xFF

total = len(image) + BASE
paras = (total + 15) // 16 + 0x10
put16(rp, paras)

print("handler %04x vec %04x counter %04x name %04x residency %04x, %d bytes, %d paragraphs, N=%d"
      % (labels["handler"], labels["vec"], labels["counter"], labels["name"],
         labels["residency"], len(image), paras, N))
io.open(OUT, "wb").write(bytes(image))
