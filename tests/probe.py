"""Write an original, silent one-frame FWS for local renderer tests."""
from struct import pack

def probe():
    bits='01110'+''.join(format(v,'014b') for v in (0,6400,0,4800))
    rect=int(bits.ljust((len(bits)+7)//8*8,'0'),2).to_bytes((len(bits)+7)//8,'big')
    body=rect+pack('<HH',24<<8,1)+pack('<H',9<<6|3)+bytes.fromhex('16a67c')+pack('<HH',1<<6,0)
    return b'FWS'+bytes([8])+pack('<I',len(body)+8)+body
