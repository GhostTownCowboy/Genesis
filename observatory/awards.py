"""Report-based achievements. Keys are durable, never derived from display text."""
import json

WORKS=[('Hanging Orchards', 0, 6, 'Fruit Has Its Ups and Downs'), ('House of Healing', 1, 5, 'A Quiet Night on Call'), ('Lantern Strait', 3, 6, 'Leave a Light On'), ('Star Tower', 5, 6, 'Time Is Looking Back'), ('Grand Exchange', 6, 5, 'Root Stock'), ('Hall of Echoes', 7, 6, 'An Encore for the Ancestors'), ("People's Archive", 8, 5, 'For the Record'), ('Warranty Office', 9, 5, 'Terms and Conditions Apply')]
GATES=[(5, 62), (15, 64), (30, 66), (50, 68), (75, 71), (110, 74), (150, 77), (200, 80)]

def great_works(w):
    p=w.get('progress')
    if not p or p[0]!=4:return []
    seed=int(w['id'],16)
    start=(seed^(seed>>8)^(seed>>16))&7
    years=(w['tick']//10-p[9])//360
    mask=w['age'][0]|(p[3]<<13)|(p[4]<<45)|(p[5]<<77)
    ideas=bin(mask).count('1')
    result=[]
    for slot,(minimum,needed) in enumerate(GATES):
        i=(start+slot)%8
        _,field,level,_=WORKS[i]
        depth=sum((mask>>k)&1 for k in ORDER[field*10:field*10+10])
        if years>=minimum and ideas>=needed and depth>=level:result.append(i)
    return result

def evaluate(w):
    rows=[]
    def grant(key,title,description,value=0,target=1):
        rows.append(dict(key=key,category=group,title=title,description=description,
                         value=min(target,int(value or 0)),target=target))
    def ladder(key,metric,value,targets,titles):
        names=titles.split('|')
        assert len(targets)==len(names)
        for n,title in zip(targets,names):
            desc=metric.format(n=f'{n:,}')
            if n==1:
                for plural,singular in [('years','year'),('births','birth'),('huts','hut'),('civilizations','civilization'),('inventions from 1 different visitors','an invention from 1 visitor'),('discoveries','discovery'),('lives','life'),('disasters','disaster'),('voyages','voyage'),('expeditions','expedition'),('victories','victory'),('wins','win'),('elections','election'),('thefts','theft'),('scandals','scandal'),('protests','protest'),('festivals','festival')]:
                    desc=desc.replace(plural,singular)
            if n==1:desc=desc.replace('1 times','once').replace('1 environmental encounters','1 environmental encounter')
            grant(key+str(n),title,desc,value,n)
    pop=w['population']
    a=w.get('age',[0]*9)
    p=w.get('progress',[0]*25)
    s=w.get('society',[0]*17)
    k=w.get('kin',[0]*14)
    mask=a[0]|(p[3]<<13)|(p[4]<<45)|(p[5]<<77)
    def knows(i):return bool(mask>>i&1)
    group='Legacy'
    grant('signal','A Light in the Window','Send a first report to the Observatory.',1)
    ladder('years','Complete {n} years in the simulation.',w['tick']//3600,
           [1,5,10,25,50,100,108,200,500,1000],
           "Four Seasons|Still Here|A Decade Together|Silver Jubilee|The Long Memory|Century Club|Oakhollow Standard|The Second Century|An Age of Legends|The Millennium")
    ladder('people','Reach a peak population of {n}.',w['peak'],[15,25,50,75,100,150,200],
           "We Need More Chairs|Everybody Knows Everybody|Standing Room Only|Beyond the Village|One Hundred Voices|No More Small Talk|Fire Marshal’s Limit")
    ladder('born','Record at least {n} births.',w['births'],[1,12,50,100,250,500,1000],
           "First Cry|A Dozen New Faces|The Baby Boom|Hundredth Birthday Party|Out of Cradles|The Endless Roll Call|A Thousand Beginnings")
    ladder('era','Reach at least development tier {n} beyond Settlement.',p[0],[1,2,3,4],'Village Charter|Township|City Lights|Crown of the Realm')
    group='Home & harvest'
    for key,label,levels,names in [
        ('food','food',[100,300,500,1000,1500,2000],"Second Breakfast|Pantry Pride|A Feast for Five Hundred|The Granary State|A Very Large Lunch Box|Emergency Snacks"),
        ('wood','wood',[50,100,500,1000,2500,4000],"Knock on Wood|Greywater’s Retirement Fund|The Lumber Baron|Splinter Economy|Some Assembly Required|Who Ordered a Forest?"),
        ('huts','huts',[1,3,10,25,40,50],"A Roof Overhead|The First Street|Neighborhood Watch|The Suburbs|Another Cul-de-Sac|Zoning Complete")]:
        ladder(key,'Report at least {n} '+label+' on hand.',w[key],levels,names)
    grant('housed','Room for Everyone','Have housing for everyone with at least 25 residents.',pop>=25 and w['huts']*4>=pop)
    grant('enough','Union Break','Stock 10 food and 8 wood per resident with at least 12 people.',pop>=12 and w['food']>=10*pop and w['wood']>=8*pop)
    grant('woodpile','The Trees Had It Coming','Have at least 500 wood and five times as much wood as food.',w['wood']>=max(500,w['food']*5))
    for i,(site,title) in enumerate(zip('farm well dock workshop market roads hospital hall castle university monument'.split(),
            "Seeds of Tomorrow|Water Works|Permission to Dock|The Makers|Open for Business|All Roads Lead Home|Do No Harm|Called to Order|Keys to the Castle|Higher Learning|Carved in Stone".split('|'))):
        grant('site'+str(i),title,'Build the '+site+'.',p[2]>>i&1)
    grant('skyline','The Complete Skyline','Build all 11 civic sites.',p[2].bit_count(),11)
    group='First contact'
    ladder('met','Meet {n} distinct civilizations by BLE.',w['met'],[1,2,3,5,10,15,24],
           "First Contact|Three Worlds Including Us|The Diplomatic Corps|The Traveling Embassy|Passport Full|The Summit|We’re Out of Name Tags")
    stories={v>>4 for v in w.get('lore',[]) if v>=16}
    gifts=[g for g in w.get('gifts',[v%16 for v in w.get('lore',[])]) if g]
    for i,(title,story) in enumerate(zip(
            "His Rootness, Mayor Turnip I|There Goes the Neighborhood|After the Storm|No Dragons Allowed|A Living Legend|Your Hut’s Extended Warranty|A Map from a Stranger".split('|'),
            "a turnip named mayor|a monster driven away|rebuilding after disaster|a guild that excludes dragons|a living legend|selling extended warranties|sailors mapping the coast".split('|')),1):
        grant('story'+str(i),title,'Hear a visitor’s story about '+story+'.',i in stories)
    grant('anthology','The Seven Tales','Collect all seven different visitor stories.',len(stories),7)
    ladder('gift','Receive inventions from {n} different visitors.',len(gifts),[1,3,5,10],
           'An Open Mind|Exchange Program|International Faculty|Foreign Correspondence')
    grant('cropgift','Agricultural Exchange','Learn crop rotation from a visitor.',1 in gifts)
    grant('adjuster','Imported Paperwork','Learn an insurance invention from a visitor.',any(g in (3,9,10,11,12) for g in gifts))
    grant('turnip','Rooted in Diplomacy','Hear the turnip mayor story and know crop rotation.',1 in stories and knows(0))
    grant('techniques','Between Field and Forest','Know both Harvest and Timber techniques.',w['ideas'].bit_count(),2)
    group='Discovery'
    ladder('ideas','Know {n} discoveries.',mask.bit_count(),[1,5,10,25,50,75,90,100],
           'Eureka!|Five Bright Ideas|The Think Tank|Quarter of the Library|Halfway to Everything|Standing on Giants|The Last Ten|Encyclopedia Complete')
    grant('classic','The Original Encyclopedia','Know all 13 original discoveries.',a[0].bit_count(),13)
    fields=['Agriculture','Medicine','Engineering','Maritime','Defense','Science','Economics','Culture','Government','Bad ideas']
    for i,field in enumerate(fields):
        grant('field'+str(i),['Green Thumb','The Healing Arts','Master Builders','Twenty Thousand Leagues','The Shield','To the Stars','Invisible Hand','Renaissance','Checks and Balances','What Could Possibly Go Wrong?'][i],
              'Complete all ten discoveries in '+field+'.',sum(knows(j) for j in ORDER[i*10:i*10+10]),10)
    group='Bright ideas'
    for i,title,idea in [
        (0,'A Well-Rounded Diet','crop rotation'),(1,'Reinventing It','the wheel'),(2,'The World’s Biggest Scam','insurance'),
        (4,'Meal Prep','lunch boxes'),(6,'Finally Friday','the weekend'),(7,'Stick With the Pointy End','pointy sticks'),
        (8,'Your Claim Is Important to Us','claims adjusters'),(9,'Some Exclusions Apply','deductibles'),(10,'Nobody Read This','fine print'),
        (11,'Warranty Department','extended warranty'),(12,'Beyond the Shore','sailing'),(28,'Wash Your Hands','germ theory'),
        (67,'One Small Step','spaceflight'),(71,'The Other Certainty','taxation'),(76,'Cancel Anytime','subscriptions'),
        (94,'Your Grass Is Too Tall','HOA'),(95,'This Could Have Been a Scroll','meetings'),(96,'Please Remove Me','reply all'),
        (97,'One Weird Trick','pop-up ads'),(98,'The Village Is Typing','social media'),(99,'Objection, Your Algorithm','AI lawyers')]:
        grant('idea'+str(i),title,'Discover '+idea+'.',knows(i))
    for key,title,desc,ids in [
        ('paper','Read the Entire Policy','Know insurance, adjusters, deductibles, fine print and extended warranty.',[2,8,9,10,11]),
        ('spam','Inbox Zero Survivors','Know meetings, reply all and social media.',[95,96,98]),
        ('capital','Everything Is a Subscription','Know credit cards, advertising and subscriptions.',[72,75,76]),
        ('belief','A Spirited Debate','Discover both religion and atheism.',[79,82]),
        ('legal','The Automated HOA','Know HOA, bureaucracy and AI lawyers.',[94,90,99]),
        ('rest','Work–Life Balance','Know lunch boxes, the weekend and the wheel.',[4,6,1])]:
        grant(key,title,desc,sum(knows(i) for i in ids),len(ids))
    group='Family'
    ladder('gen','Record {n} generations.',k[0],[2,3,5,10,20,50],'The Next Chapter|Grandparents|Deep Roots|Family Forest|The Ancestors Are Watching|A Dynasty')
    ladder('clan','Have {n} living members in one family.',k[2],[10,25,50,100],'Family Table|Reunion Committee|We Need a Bigger Table|One Very Long Holiday Dinner')
    ladder('life','Record a completed life of at least {n} years.',k[9],[70,80,90,100,110],'A Life Well Lived|Eight Decades|Living History|A Hundred Candles|Older Than the Archives')
    ladder('mem','Enter {n} lives in the memorial records.',k[13],[1,10,50,100,500],'In Memoriam|Names in Stone|Garden of Memory|We Remember|The Long Roll')
    grant('legendmem','Legends Never Leave','Record a departed legend.',bool(k[10]))
    for i,custom in enumerate(['nepotism','retirement','inheritance','funerals','midlife crisis','life insurance']):
        grant('custom'+str(i),['My Nephew Is Qualified','Gone Fishing','Where There’s a Will','A Proper Farewell','Bought a Boat','The Final Premium'][i],
              'Develop the custom of '+custom+'.',k[12]>>i&1)
    grant('customs','Tradition!','Develop all six customs.',k[12].bit_count(),6)
    group='Adventures'
    for key,metric,value,levels,names in [
        ('storm','disasters',a[1],[1,5,15,50,100],"Rough Weather|Still Standing|Emergency Management|The Resilient|A Hundred Calamities"),
        ('sail','voyages',w.get('voyages',0),[1,10,50,100,250,500,1000],"Seafarers|Sea Legs|The Blue Horizon|A Hundred Sails|No Land in Sight|Admiralty|A Thousand Departures"),
        ('trips','expeditions',a[2],[1,10,25,50,100,250],"Out the Gate|Trailblazers|The Adventurers’ Guild|Frequent Flyer|Here Be Dragons|Are We There Yet?"),
        ('wins','expedition victories',a[3],[1,5,20,50,100],"A Hero’s Return|Battle Tested|Veterans|A Banner of Victories|The Centurions"),
        ('hero','wins by a single hero',a[5],[1,3,5,10],"Local Hero|Legend|Songs Will Be Sung|Plot Armor")]:
        ladder(key,'Report at least {n} '+metric+'.',value,levels,names)
    grant('retreat','Tactical Withdrawal','Have six more expedition departures than victories.',max(0,a[2]-a[3]),6)
    group='Society'
    for i,name in enumerate(['Chieftain','Council','Republic'],1):
        grant('regime'+str(i),['Chief Concern','Take It to Committee','We the People'][i-1],'Reach '+name+' government or later.',s[0]>=i)
    for key,metric,value,levels,names in [
        ('elections','elections',s[9],[1,5,10,25],"The Polls Are Open|Campaign Season Again|Ten Trips to the Polls|The Peaceful Transfer"),
        ('thefts','thefts',s[10],[1,10,50],"Missing Timber|Neighborhood Crime Wave|Grand Theft Lumber"),
        ('scandals','scandals',s[11],[1,3,10],"Castle? What Castle?|Nothing to See Here|The Inquiry Needs an Inquiry"),
        ('protests','protests',s[12],[1,5,10],"The First Picket|People Power|Professional Sign Makers"),
        ('festivals','festivals',s[13],[1,5,25,100],"Bread and Circuses|Five More Minutes|Party Planning Committee|The Never-Ending Weekend")]:
        ladder(key,'Report at least {n} '+metric+'.',value,levels,names)
    for i,(title,metric,n) in enumerate([('Happy Campers','happiness',80),('A Trusted Hand','trust',75),('A Higher Power','faith',50),('Lock Your Doors','crime',20),('The Swamp','corruption',35)]):
        grant('mood'+str(i),title,f'Report {metric} of at least {n}.',s[4+i],n)
    grant('watch','A Quiet Night','Reach 50 people with zero crime in a society report.',bool(w.get('society')) and pop>=50 and s[7]==0)
    grant('trade','Master of All Trades','Have living residents in all 13 professions.',sum(bool(n) for n in p[12:]),13)
    grant('army','An Army of Adjusters','Employ at least five claims adjusters.',p[24],5)
    grant('redtape','More Suits Than Scrubs','Have at least three politicians and more politicians than physicians.',p[23]>=3 and p[23]>p[20])
    group='Sightings'
    for code,title,what in [
        (16,'Swamp Thing','a bog troll victory'),(17,'Mind the Ceiling','a cave goblin victory'),(18,'Tax Exemption','a tax dragon victory'),
        (19,'Peace Was Never an Option','a victory over angry geese'),(23,'Honk If You Surrender','a retreat from angry geese'),
        (26,'Waterfront Property','a flood'),(30,'Automatic Renewal','a premium collection'),(31,'We’ve Been Trying to Reach You','a warranty call'),
        (34,'It Belongs in a Museum','a recovered relic'),(35,'Should Have Brought a Map','an explorer lost in the ruins'),
        (37,'Catch of the Day','a fishing haul'),(38,'Finders Keepers','a salvaged wreck'),(39,'Sole Survivor','a fishing boot'),
        (42,'Passing the Torch','an elder mentoring someone'),(33,'Into the Unknown','a departure for the ruins'),
        (44,'The Check Cleared','a life insurance payout'),(54,'Will Trade Wood for Food','a town food exchange')]:
        grant('event'+str(code),title,'Catch '+what+' in a report.',a[6]==code or (code==54 and s[14]==8))
    group='The World Beyond'
    aid,harm,last,e,visits,animals,terrain,recent,when=w.get('beyond',[0]*9)
    ladder('assist','Offer assistance {n} times.',aid,[1,5,10,50],'A Helping Hand|Good Neighbor|The Relief Committee|A Lifetime of Care')
    ladder('harm','Choose adversity {n} times.',harm,[1,5,10],'An Inconvenience|A String of Bad Luck|Who Keeps Doing That?')
    ladder('sight','Witness {n} environmental encounters.',visits,[1,10,100,500,1000],'A Rustle in the Grass|Well Traveled|The World Beyond|Frequent Wanderer|Touch Grass')
    ladder('animals','Observe wildlife {n} times.',animals,[1,25,100],'A Wild Visitor|Field Naturalist|The Wildlife Society')
    grant('balance','Mixed Signals','Report equal, nonzero assistance and adversity totals.',aid>0 and aid==harm)
    grant('snack','The Emergency Turnip','Report the giant turnip as the most recent intervention.',e==6)
    group='Great Works'
    built=great_works(w)
    for i,(name,_,_,title) in enumerate(WORKS):
        grant('work'+str(i),title,'Complete the '+name+'.',i in built)
    grant('works4','Half the Skyline','Complete four Great Works.',len(built),4)
    grant('works8','Built to Last','Complete all eight Great Works.',len(built),8)
    return rows

ORDER=[0, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 1, 32, 33, 34, 35, 36, 37, 38, 39, 40, 12, 41, 42, 43, 44, 45, 46, 47, 48, 49, 7, 50, 51, 52, 53, 54, 55, 56, 57, 58, 3, 59, 60, 61, 62, 63, 64, 65, 66, 67, 2, 68, 69, 70, 71, 72, 73, 74, 75, 76, 4, 6, 77, 78, 79, 80, 81, 82, 83, 84, 5, 85, 86, 87, 88, 89, 90, 91, 92, 93, 8, 9, 10, 11, 94, 95, 96, 97, 98, 99]

def record(con,w):
    con.executemany('INSERT OR IGNORE INTO achievements VALUES (?,?,?,?)',
        ((w['id'],r['key'],w['seen'],w['tick']) for r in evaluate(w) if r['value']>=r['target']))

def initialize(con):
    con.execute('''CREATE TABLE IF NOT EXISTS achievements(
        id TEXT, badge TEXT, seen INTEGER, tick INTEGER, PRIMARY KEY(id,badge))''')
    # Re-evaluate the latest retained report when a new catalog is installed.
    for body, in con.execute('SELECT body FROM worlds'):
        record(con,json.loads(body))

def gallery(con,uid):
    row=con.execute('SELECT body FROM worlds WHERE id=?',(uid,)).fetchone()
    if not row:return None
    w=json.loads(row[0])
    got={key:(seen,tick) for key,seen,tick in con.execute(
        'SELECT badge,seen,tick FROM achievements WHERE id=?',(uid,))}
    totals=dict(con.execute('SELECT badge,count(*) FROM achievements GROUP BY badge'))
    items=evaluate(w)
    for r in items:
        key=r['key']
        r['owners']=totals.get(key,0)
        if key in got:r['seen'],r['tick']=got[key]
    return dict(items=items,seen=w['seen'],id=uid)
