import json, math, collections,sys
d=json.load(open(sys.argv[1]))
ok=collections.Counter(); tot=collections.Counter(); oko=collections.Counter(); st=collections.Counter()
for x in d:
    if x['ref']:
        c=x['cat']; tot[c]+=1; r=x['ref'][1]
        if x['root']>0 and r>0 and abs(12*math.log2(x['root']/r))<1.0: ok[c]+=1
        if x['old']>0 and r>0 and abs(12*math.log2(x['old']/r))<1.0: oko[c]+=1
        if x['st']>0 and x['ref'][0]>0 and abs(12*math.log2(x['st']/x['ref'][0]))<2.0: st[c]+=1
print('new',dict(ok),'old',dict(oko),'start',dict(st),'tot',dict(tot))
for k in ('sf','root'):
  v=collections.defaultdict(list)
  for x in d: v[x['cat']].append(x[k]>0)
  print(k,{c:f"{sum(q)}/{len(q)}" for c,q in v.items()})
