# Upper-bound analysis: relax constraints to see where the gap is.
import sys, numpy as np
from scipy.optimize import linear_sum_assignment
f=open(sys.argv[1]).read().split(); p=0
def nx():
    global p; p+=1; return f[p-1]
n=int(nx()); L0=int(nx()); B=int(nx())
Q=np.zeros(n);O=np.zeros(n);pin=np.zeros(n);pout=np.zeros(n)
for i in range(n): Q[i]=float(nx());O[i]=int(nx());pin[i]=int(nx());pout[i]=int(nx())
S=np.array([float(nx()) for _ in range(n*n)]).reshape(n,n)
R=np.array([float(nx()) for _ in range(n*n)]).reshape(n,n)
U=Q.sum()+100*(n-1)
# Gmax: assignment with a dummy node (path = cycle through dummy)
M=np.zeros((n+1,n+1)); M[:n,:n]=S; np.fill_diagonal(M,-1e9)
r,c=linear_sum_assignment(-M); Gmax=M[r,c].sum()
Rm=np.zeros((n+1,n+1)); Rm[:n,:n]=R; np.fill_diagonal(Rm,1e9)
r,c=linear_sum_assignment(Rm); Emin=Rm[r,c].sum()
o=sorted(range(n),key=lambda a:O[a]/pin[a]); ctx=L0; C=0
for a in o: C+=pin[a]*ctx+pout[a]*O[a]; ctx+=O[a]
print(f"Gmax<={Gmax:.1f} Emin>={Emin:.3f} Cmin>={C:.4g} Cmin/B={C/B:.4f} quality_ub={(Q.sum()+Gmax)/U:.4f}")
