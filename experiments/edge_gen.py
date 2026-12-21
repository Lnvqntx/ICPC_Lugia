import random, sys
def write(path, n, L0, B, Q, O, pin, pout, S, R, edges, lr):
    w=[f"{n} {L0} {B}"]
    for i in range(n): w.append(f"{Q[i]} {O[i]} {pin[i]} {pout[i]}")
    for M in (S,R):
        for i in range(n): w.append(" ".join(M[i]))
    w.append(str(len(edges))); w += [f"{u} {v}" for u,v in edges]; w += [f"{l} {r}" for l,r in lr]
    open(path,"w").write("\n".join(w)+"\n")
def cost(order,L0,O,pin,pout):
    c=0;ctx=L0
    for a in order: c+=pin[a-1]*ctx+pout[a-1]*O[a-1]; ctx+=O[a-1]
    return c
def base(n,seed,zeroO=False,zeroSR=False):
    random.seed(seed)
    Q=[random.choice(["0","12.5","100","7.25"]) for _ in range(n)]
    O=[0 if zeroO else random.randint(0,50000) for _ in range(n)]
    pin=[random.randint(1,10000) for _ in range(n)]; pout=[random.randint(1,10000) for _ in range(n)]
    S=[["0" if (i==j or zeroSR) else f"{random.uniform(0,100):.2f}" for j in range(n)] for i in range(n)]
    R=[["0" if (i==j or zeroSR) else f"{random.uniform(0,1):.3f}" for j in range(n)] for i in range(n)]
    return Q,O,pin,pout,S,R
out=sys.argv[1]
# 1 N=2
Q,O,pin,pout,S,R=base(2,1); write(f"{out}/e01_n2.txt",2,5,10**15,Q,O,pin,pout,S,R,[],[(1,2),(1,2)])
# 2 chain forced order N=500, budget exactly its cost
n=500;Q,O,pin,pout,S,R=base(n,2); order=list(range(1,n+1)); random.shuffle(order)
edges=[(order[k],order[k+1]) for k in range(n-1)]
write(f"{out}/e02_chain.txt",n,200000,cost(order,200000,O,pin,pout),Q,O,pin,pout,S,R,edges,[(1,n)]*n)
# 3 fixed windows l=r
n=500;Q,O,pin,pout,S,R=base(n,3); order=list(range(1,n+1)); random.shuffle(order)
lr=[None]*n
for k,a in enumerate(order): lr[a-1]=(k+1,k+1)
write(f"{out}/e03_fixed.txt",n,1,cost(order,1,O,pin,pout),Q,O,pin,pout,S,R,[],lr)
# 4 Smith order is the only budget-feasible-ish order: B = min cost exactly, no constraints
n=500;Q,O,pin,pout,S,R=base(n,4); o=sorted(range(1,n+1),key=lambda a:O[a-1]/pin[a-1])
write(f"{out}/e04_budget_min.txt",n,1000,cost(o,1000,O,pin,pout),Q,O,pin,pout,S,R,[],[(1,n)]*n)
# 5 all O=0 and S,R zero, Q zero
n=500;Q,O,pin,pout,S,R=base(n,5,zeroO=True,zeroSR=True); Q=["0"]*n
write(f"{out}/e05_zeros.txt",n,1,10**15,Q,O,pin,pout,S,R,[],[(1,n)]*n)
# 6 N=1 Q=0 (U=0)
write(f"{out}/e06_n1.txt",1,1,10**15,["0"],[50000],[10000],[10000],[["0"]],[["0"]],[],[(1,1)])
# 7 star precedence: node 1 before all, node 2 after all, narrow windows around a random order
n=500;Q,O,pin,pout,S,R=base(n,7); order=list(range(1,n+1)); random.shuffle(order)
edges=[(order[0],order[k]) for k in range(1,n)]+[(order[k],order[-1]) for k in range(1,n-1)]
edges=edges[:5000]
lr=[None]*n
for k,a in enumerate(order): lr[a-1]=(max(1,k+1-2),min(n,k+1+2))
write(f"{out}/e07_star_narrow.txt",n,77,cost(order,77,O,pin,pout),Q,O,pin,pout,S,R,edges,lr)
# 8 budget tight to a random constrained order with tight windows (width 1)
n=500;Q,O,pin,pout,S,R=base(n,8); order=list(range(1,n+1)); random.shuffle(order)
lr=[None]*n
for k,a in enumerate(order): lr[a-1]=(max(1,k),min(n,k+2))
write(f"{out}/e08_width1_tightB.txt",n,200000,cost(order,200000,O,pin,pout),Q,O,pin,pout,S,R,[],lr)
