# who: (voice id, how he speaks)
C=dict(
Hellwig=('oylComjHJMHCmqidJk2u','calm, quiet authority'),Brandt=('Jvf6TAXwMUVTSR20U0f9','steady, dry humour'),Ritter=('IsC5x9dr2Ii3Qcxbkusu','brisk, clear'),Tann=('F5CUOQH2OaKiPUv43oaU','dreamy, warm'),
Achtermann=('LDCdGI9VBV7e0FNytPbb','dry, precise'),Albers=('zNGIoP4Eckj0qRgP1Z9z','lively, amused'),Weill=('VpXoNkixdNPG6XO3p7A1','gentle, wry'),Ostertag=('zOiHgIXvyjLWTu0bYz48','hearty, grumbling'),
Harder=('uWjgUwvlRVb9s2zMRz8v','enthusiastic'),Krull=('ndyktyz9kUWVz5ifOP2H','clipped, short'),Lang=('BAgbHp3Pu6MTiI19RVDU','slow, homely, elderly'),Lorenzen=('A4Yn8VXRxdefW577r0SK','polite, attentive'),
Huber=('okzH9UkgTIRGZ8GLsj40','loud, blustering, warm'),Pohl=('VatflTWtrbEh3nBzvwpy','rough, soft hearted'),Seifert=('U3tF5FqXdDfiX7f26731','vain, excited'),Zahn=('SNIP','boyish, cheerful'),
Engel=('ETg78gm5zdJNsGAMeu97','smooth, confidential'),Kern=('kU1Fu9pyfEvPnMpoV67R','cheeky, quick'),Winkler=('BAG2','matter of fact'),Dorn=('GPBBjrk6CPiyqFV69DgC','cheerful, loud'),
Raab=('nqO87B8fCWbsLW3EbuFi','quiet, distinguished'),Lessing=('FFxOzjvwsscARJlhbn9n','romantic, dramatic'),Fink=('Fftx7E5hQ0N8c7dfdNpd','bright, hungry'),Brühl=('77zvir9P2rCWN6psoCbE','playful, sly'),
Sauer=('0gvc1SEskdch4DaM8mAA','fussy, correct'),Ohl=('V0F28cOOP3tX9DJ9XoxM','shy, friendly'),Stamm=('lnseCGUzFJXJGyvJ0gwP','low, slow, night voice'),Rohr=('AeiE979m9Pn6sJLV8CAC','young, know it all'),
Kampmann=('FRAU','unshockable, dry'),Weiß=('LINA','quick, firm, kind'),Kühn=('KERS','calm, plain'),Frost=('cMnMwhoOlFYOQDBWBwU1','lively, storytelling'),
Maurer=('CnTRFeXku5Q4B6WgoiqZ','fearless, easygoing'),Teich=('SFblooY4a0urfzDHoVuI','very quiet, few words'),Beck=('skyGI9mxPxoJlbmkzCWq','calm, slow'),Carstens=('VmPkIaPdP997cjIfBWRB','eager, breathless'),
Steffen=('AxqgXe9z4gMqt4gvyRfG','quiet, northern'),Hein=('DOuWcqSlCeZcvquQhKs8','fatherly, warm'),Thiede=('TpRMTkzvEA171DUvWfgn','alert'),Moll=('ePq0nhpHQHo8zKNrjiFX','worried, superstitious'),
Arndt=('YODngxkEJz04zlzfimkg','jazzy, relaxed'),Stolz=('427n7C3I5BVw2PRRajx2','distracted, polite'),Papke=('crSbS9ABBBabUbnpWzT3','official, precise'),Eck=('vDwyDGr1eD8s7GL6PX9i','quiet, observant'),
Krenz=('3opkaljuIF9TpIUYfdEx','gruff, affectionate'),Bähr=('6qywo1mnr9QS1iNi67no','deep, blunt'),Mai=('JYudphO8UYOu2c2dTwFg','a little too loud, cheerful'),Hunold=('4LGl9vcIlBA26XGSPOpo','nervous energy'),
Preuß=('0ZCNS8ylUzwSNXteStas','warm, homely'),Lutz=('aCxkVkS9zdKpVTaYr3MZ','patient, slow'),Graf=('hiRIE2rUsBxDiYaYgOk2','theatrical, playful'),Nolte=('8VMsrQmYg4s8FpI8THTw','thoughtful, slow'),
Voss=('K8Fi559G4NntrHtqsKhK','rough, jolly'),Ahrens=('9HyzfgpuRn1BjENFYeCI','wistful, friendly'),Kindl=('3LE5xU7hhbe7q6eJpyFI','warm, musical'),Fuchs=('DXnPgGs5huxMEWkm71e9','dry, grumbling'),
Reich=('InLtacktnBeWTgU6rBwe','sporty, lively'),Wolf=('LdH3BDLqhNcq7kil2o2r','soft, full of wonder'),Behr=('ACMp1hg7ZfMxI58VUD5N','exact, serious'),Loos=('AF3c6M1Rxx8bySdvd2FN','old storyteller'),
Wiegand=('U2swAVvmpE98PJAkPUMP','shouting orders across a field'),Doyle=('8HqWeGHxemL3oTtnmuF7','big, friendly, shouting over wind'),Oskar=('A1Er13FF7pTf5zVFXe3J','shy, moved'),Radio=('zExQI15l0KINZ2DogVTc','excited 1930s American radio announcer'))
import json,glob
def find(pat,name):
    for f in glob.glob('/tmp/claude-tool-results/*/*.txt'):
        try: d=json.load(open(f))
        except Exception: continue
        for v in d.get('voices',[]):
            if v['name'].startswith(name): return v['voice_id']
    raise SystemExit(name)
for w,n in dict(Zahn="Trixi",Winkler='Christian - freundlich',Kampmann='Frau Dr. Hansen',Weiß='Lina ',Kühn='Kerstin').items(): C[w]=(find(0,n),C[w][1])
ids=[v[0] for v in C.values()]; assert len(set(ids))==len(ids),[i for i in ids if ids.count(i)>1]
