# cars.txt -> dials.inc (for the plugin) or looks.inc (for the pictures).  usage: gen.py cars.txt out.inc [names]
import re,sys,os
here=os.path.dirname(os.path.abspath(__file__))
M=(1<<64)-1
def rot(x,r): return((x<<r)|(x>>(64-r)))&M
def fm(k):
    k^=k>>33;k=k*0xff51afd7ed558ccd&M;k^=k>>33;k=k*0xc4ceb9fe1a85ec53&M;return k^(k>>33)
def key(b):  # a model's name in the game: MurmurHash3 x64 128, the low half
    h1=h2=0;c1=0x87c37b91114253d5;c2=0x4cf5ad432745937f;n=len(b)
    for i in range(n//16):
        k1,k2=(int.from_bytes(b[i*16+j:i*16+j+8],'little') for j in(0,8))
        h1^=rot(k1*c1&M,31)*c2&M;h1=(rot(h1,27)+h2)*5+0x52dce729&M
        h2^=rot(k2*c2&M,33)*c1&M;h2=(rot(h2,31)+h1)*5+0x38495ab5&M
    t=b[n//16*16:];k1=int.from_bytes(t[:8],'little');k2=int.from_bytes(t[8:],'little')
    if len(t)>8:h2^=rot(k2*c2&M,33)*c1&M
    if t:h1^=rot(k1*c1&M,31)*c2&M
    h1^=n;h2^=n;h1=h1+h2&M;h2=h2+h1&M;h1=fm(h1);h2=fm(h2);return h1+h2&M
ELECTRIC={'neon','raiden','lectro','pulsebike','eboost','caddy','mobilityscooter'}
TURBO=set('akane baller8 bandito banshee bison1800 bison3800 caracara4x4 carbonizzare comet7 coquette4 dubsta elegy emerus furia gresleyxt greta hellion infernus2 italirsx jugular marshall patriot3 penumbra penumbraff sandking_4dr speedo spritz sugoi sultan thrax toros vitello vstr willard zorrusso'.split())
def col(t,n=None):
    a,_,b=t.partition('/')
    if not b:
        r,g,bl=(int(a[i:i+2],16) for i in(0,2,4))
        b=a if n else '%02X%02X%02X'%tuple(int(v*.7) for v in(r,g,bl))
    return '0x%s, 0x%s'%(a,b)
rows=[];cat='';turbo=[]
for l in open(sys.argv[1]):
    l=l.rstrip('\n')
    if l.startswith('##'):cat=l[3:];continue
    if not l.strip() or l[0]=='#':continue
    f=[x.strip() for x in l.split('|')];assert len(f)==6,l
    lay=f[1].split();assert len(lay)==7,l
    fam,var=re.match(r'(\D+)(\d)',lay[0]).groups();lay[1]={'ShareTech':'Saira'}.get(lay[1],lay[1])
    c=f[2].split();assert len(c)==5,l
    nums=f[3].split();assert len(nums)==5,l
    k=0 if f[0][0]=='@' else key(f[0].encode())
    look='{0x%016Xull, %s, %s, %s, %s, 0x%s, 0x%s, 0x%s, %s, "%s", "%s"}'%(k,fam+', '+var,', '.join(lay[1:]),col(c[0]),col(c[1],1),*c[2:],', '.join(nums),f[4],f[5])
    rows.append((f[0],look,cat))
    if f[0] in TURBO:turbo.append('0x%016Xull'%k)
ids=[r[1].split(',',1)[1] for r in rows]
print(len(rows),'dials,',len(set(ids)),'different')
with open(sys.argv[2],'w') as o:
    for n,look,cat in rows:
        if len(sys.argv)>3:
            if sys.argv[3]!='all' and not re.fullmatch(sys.argv[3],n):continue
            e=(n in TURBO)*1+(cat in('Super','Sports','Muscle','Sports Classics') and n not in TURBO)*2
            if n in('emerus','sultan','elegy','penumbraff'):e=3
            o.write('{"%s", %s, 60, %s, %d},\n'%(n,look,'true' if n in ELECTRIC else 'false',e))
        else:o.write(look+(',  // '+n)+'\n')
if len(sys.argv)==3:
    open(sys.argv[2].replace('dials.inc','turbo.inc'),'w').write(',\n'.join(turbo)+'\n')
