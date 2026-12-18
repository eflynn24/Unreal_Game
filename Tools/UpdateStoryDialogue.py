"""Apply the requested Daniel Ward story. Preserve audio only for identical lines."""
from pathlib import Path
import json,re
root=Path(__file__).resolve().parents[1];path=root/'Tools/WorldDialogue.json';d=json.loads(path.read_text())
def scene(key,rows):d[key]=[r.split('|',1) for r in rows.strip().splitlines()]
scene('evelyn',"""Evelyn|I'll be with you in a—
Evelyn|Oh, my God.
Protagonist|Evelyn?
Evelyn|They told me you might be coming, but I didn't think...
Evelyn|Look at you. You're all grown up.
Protagonist|I'm sorry. I don't really remember much about being here.
Evelyn|That's alright, sweetheart. You were little.
Evelyn|Sit down. Let me bring you something to eat.
Evelyn|Your relative and I were exceptionally close. I used to see them nearly every day.
Evelyn|The motel was much more successful then. Full through the summer, with families who came back year after year.
Evelyn|Now, a lot of people are depending on the redevelopment for work. It's hard to argue with someone who needs to pay the bills.
Evelyn|In those last months, your relative grew so withdrawn. They stopped telling me what was worrying them. I wish I'd pushed a little harder.""")
scene('evelyn_topic_0','''Evelyn|The motel used to be full through the summer. Workers, families, people who came back every year. Your relative knew their names.
Evelyn|In those last months, they stopped coming in so often. When they did, they seemed to be listening for something I couldn't hear.''')
scene('evelyn_topic_1','''Evelyn|Vale calls it a new beginning. For some people it might be. The diner needs repairs, and there are families counting on the jobs.
Evelyn|It is hard to ask someone to turn down a wage because you don't trust the person offering it.''')
scene('evelyn_topic_2','''Evelyn|The industrial facility supported this town for years. When it closed, people made arrangements to get by.
Evelyn|Some of those arrangements lasted much longer than anyone expected.''')
scene('story_show_envelope',"""Evelyn|They gave this to Walter?
Protagonist|Apparently.
Evelyn|I told them not to involve you.
Protagonist|Involve me in what?
Evelyn|Not here.
Evelyn|Come back another time, when the diner's closed. There are things I should have said a long time ago.""")
scene('diner','''Claire|You're the new owner of the motel, right?
Protagonist|Word travels fast around here.
Claire|There isn't much else for it to do. I'm Claire Hayes, with the local paper.
Claire|I've been working on a story about some of the properties Vale's been trying to acquire. Yours is particularly interesting.
Protagonist|Why?
Claire|Your relative and I spoke a few times. They were going to help me with something, but... Obviously, things didn't work out.
Claire|I'm looking for old guest registration records, business correspondence, and anything relating to a man named Daniel Ward.
Protagonist|Who was he?
Claire|A guest at your motel. He disappeared years ago.
Protagonist|And you think there are records of that?
Claire|I think your relative knew more than they were comfortable telling me.''')
scene('diner_request','''Claire|Will you look through the motel's records? You decide what you are willing to share.''')
scene('story_claire_question','''Protagonist|What are you actually investigating?
Claire|Property acquisitions, financial arrangements, and what happened to Daniel Ward. I can show you the facts I have. I won't pretend the gaps are proof.
Claire|Daniel asked questions about the industrial facility. Then he vanished, and some of the people he spoke to stopped talking.''')
scene('story_envelope','''Walter|Your relative asked me to give you this. An envelope, and the key to the old storage cabinet.
Protagonist|You waited until now?
Walter|I thought you should have a little time to find your feet first.
Previous owner's note|If Evelyn still has the diner, show her this. Ask about the room we never closed. I should have told you myself.
Walter|The diner is in town. Take your car; the county roads lead to Main Street.''')
scene('story_registration','''Guest registration — Room 107|Daniel Ward. Arrival recorded. Departure blank. The reservation was never formally closed.
Protagonist|No checkout signature. No forwarding address. Someone kept this page separate from the other registers.''')
scene('story_storage_locked','''Storage cabinet|The old cabinet is locked. Walter's envelope contains the key.''')
scene('story_maintenance','''Room 107 maintenance log|107 — Do not clear belongings. Authorization: W. Bennett.
Protagonist|These entries continued long after Daniel was supposed to have disappeared. Walter was still authorizing access.''')
scene('story_payments','''Historical financial statement|Room 107 — unavailable for reservations. Holding payments received from Northwood Property Holdings.
Protagonist|The room kept generating payments, even though nobody could book it. These are old payments, not current guest charges.''')
scene('story_walter_room','''Walter|There were things in that room that belonged to someone.
Protagonist|Daniel Ward?
Protagonist|Why were people still paying for the room after he disappeared?
Walter|You need to understand something. Not everything that happened here was a business transaction.
Protagonist|Then what was it?
Walter|I think that's enough for tonight.''')
scene('story_adrian_offer','''Adrian|Adrian Vale. I hope I'm not arriving too early. Welcome to the neighborhood.
Adrian|Your relative and I never quite agreed on what this property could become. I'd like us to start with a conversation.
Adrian|We can provide $1,500 in financing. In return, Vale receives fifteen percent of the profits from any new commercial venture we help you establish.
Adrian|The written proposal lists our acquisition partners, including Northwood Property Holdings. Take your time with it.''')
scene('story_connection','''Protagonist|Northwood Property Holdings paid to keep Room 107 unavailable. Now it is one of the businesses involved in Vale's redevelopment.
Protagonist|The documents establish a financial connection. They don't tell me why Daniel disappeared, or who knew what.''')
scene('story_revelation','''Journal|The same name appears in the old motel statements and the current acquisition proposal. Who should learn about this connection?''')
scene('story_reveal_claire','''Protagonist|Northwood paid for Room 107 after Daniel vanished. It's in the redevelopment proposal too.
Claire|Let me copy the dates. This gives us something to check against the public records. A connection is a lead, not the whole story.
Protagonist|Was Daniel investigating the past, or something still happening?
Claire|That's the question we need to answer.''')
scene('story_reveal_walter','''Protagonist|The company paying for Daniel's room is involved in the redevelopment. You authorized keeping his things there.
Walter|I kept a promise. That doesn't mean I knew what every payment was for.
Protagonist|Then help me understand the part you did know.
Walter|There were employees at the facility who talked to Daniel. Find out what they told him before you decide what I am.''')
scene('story_reveal_adrian','''Protagonist|Northwood was paying for an unavailable room long after Daniel Ward disappeared. It appears in your proposal.
Adrian|Northwood has held interests here for years. I won't explain records I haven't seen.
Protagonist|Then understand that I will examine every agreement carefully.
Adrian|You should. Anyone asking you to sign without reading is asking too much.''')
scene('story_evelyn_future','''Evelyn|Vale made an offer for the diner. I'm behind on payments, and the repairs cost more than I have.
Evelyn|I don't want pity. I need to know if there is a way to keep the doors open.
Protagonist|We could invest together, arrange a purchase, or cover what you need without changing ownership.
Evelyn|Or I could leave. People keep telling me how easy that would be.''')
scene('story_interviews','''Public industrial interview register|Daniel Ward interviewed several former employees of the industrial facility before his disappearance. One interview is identified by the initials W. B.
Protagonist|The personnel index should identify that employee.''')
scene('story_walter_interview','''Personnel index|Walter Bennett — former maintenance employee. Interviewed by Daniel Ward.
Protagonist|Walter wasn't only keeping the room. He was one of the people Daniel came here to speak to.''')
scene('story_walter_admission','''Walter|I left things out when they asked me what Daniel had been doing. I helped keep information out of the original investigation.
Protagonist|Because someone paid you?
Walter|I was afraid of what it would do to my family. That was my reason. Other people had their own.
Walter|It doesn't make what I did right. But don't give everyone the same motive because it makes a cleaner story.''')
scene('story_investors','''Adrian|Your businesses are becoming part of this town's future. I can introduce investors and open the commercial property portfolio to you.
Adrian|An additional $2,000 would carry a twenty percent share of future commercial profits. You can also proceed without my financing.
Protagonist|And if the records give me a stronger negotiating position?
Adrian|Then propose terms. Five percent for $1,000, if you have established the connection and intend to use it.''')
scene('story_noah','''Noah|I keep looking at bus times. There's work elsewhere, and I'm tired of waiting for the next promise here.
Protagonist|Would you want to stay if things changed?
Noah|Maybe. But I don't want to owe someone the rest of my life for helping me through a bad month.''')
scene('story_noah_regular','''Noah|Coffee is still affordable. So I come here and pretend that means the whole town is doing fine.
Noah|Evelyn knows when to talk and when to let a person sit.''')
scene('story_confidentiality','''Private remittances|Payments to the previous owner were described as consideration for keeping specified information confidential.
Protagonist|They accepted money. The letters don't say they knew everything, and they don't erase the choice they made.''')
scene('story_article','''Claire|I'm preparing the article. The documents you found could seriously damage the redevelopment company's reputation.
Claire|Jobs, investment, your own businesses—there will be consequences. Keeping it quiet has consequences too.
Claire|I need your decision about the documents. We can publish, hold them, seek stronger evidence, or you can take this to Adrian privately.''')
scene('story_article_adrian','''Protagonist|Claire has a story. I have documents supporting parts of it. Before I decide what to share, I want you to account for these arrangements.
Adrian|I'll agree to an independent review of the transactions. I cannot promise that every investor stays, or that every person welcomes the answers.
Protagonist|Then put that commitment in writing. I am keeping my copies.''')
scene('story_stronger_evidence','''Worker correspondence|Independent letters confirm the remittance dates and describe separate efforts to keep information out of public view. The accounts disagree about motives and about Daniel's final movements.
Protagonist|This corroborates the financial arrangements. It still doesn't resolve Daniel's disappearance.''')
scene('story_owner_testimony','''Unsent statement|The previous owner had been preparing to speak publicly about their own involvement in the town's financial arrangements. Included are access authorizations for the former facility and records held at several former residents' properties.
Protagonist|They meant to tell people what they had done. They never got the chance.
Journal|Some accepted money. Some protected their families. Some feared losing their livelihoods. Others exploited the situation. These were separate choices made over many years; Daniel's fate remains unresolved.''')
scene('story_private_evelyn','''Evelyn|Your relative wanted to put things right. I told them involving you would only pass the burden along.
Evelyn|I knew they were afraid. I didn't know every reason. If you want the truth, leave room for what people don't know as well as what they won't say.''')
scene('story_food','''Evelyn|Coffee's three dollars. Pie and coffee is eight; a hot meal is twelve. What can I bring you?''')
scene('story_help','''Evelyn|If you're offering, those cups by the window need clearing. You don't have to buy a piece of the place to help.''')
scene('story_clear_tables','''Protagonist|You gather the used cups and clear the table, giving Evelyn a little more time behind the counter.
Evelyn|Thank you, sweetheart. Small things count too.''')
scene('story_rest','''Reception|You can rest until the following morning. Existing bookings and employees keep operating while time passes.''')
scene('story_warehouse','''Commercial prospectus|Northwood Warehouse — asking price $2,000. A modest operating property, with returns exposed to local commercial confidence and any investor profit share you accepted.''')
scene('story_locked_facility','''Industrial gate|Access is restricted. The previous owner's final correspondence may contain written authorization.''')
scene('story_facility','''Industrial records|The surviving records show different agreements made at different times. Worker accounts, payments and ownership changes do not point to one shared motive.
Protagonist|Daniel interviewed people here. I can follow the records without pretending I already know how his story ended.''')
scene('story_locked_property','''Private archive|The records are held under the former owner's authority. You need their written authorization.''')
scene('story_property','''Former resident's archive|Letters describe mortgage pressure, threatened job losses and opportunities that benefited the people arranging them. Some people were afraid; others saw a chance to profit.
Protagonist|Understanding a reason isn't the same as excusing a choice.''')
# Remove all obsolete missing-person names from displayed text. Changed pairs lose audio.
for rows in d.values():
 for row in rows:row[1]=row[1].replace('Emily Carter','Daniel Ward').replace('Emily','Daniel')
path.write_text(json.dumps(d,indent=2,ensure_ascii=False)+'\n')
inl=root/'Source/EvergreenVentures/Private/EvergreenWorldDialogue.inl';old=inl.read_text();clips={}
pattern=r'\{TEXT\("((?:\\.|[^"\\])*)"\),TEXT\("((?:\\.|[^"\\])*)"\),TEXT\("((?:\\.|[^"\\])*)"\)\}'
for a,b,c in re.findall(pattern,old):
 try:clips[(json.loads('"'+a+'"'),json.loads('"'+b+'"'))]=json.loads('"'+c+'"')
 except ValueError:pass
def t(s):return 'TEXT('+json.dumps(s,ensure_ascii=False)+')'
out=['// Generated by Tools/UpdateStoryDialogue.py. Audio is retained only for identical text.','struct FWorldLine { FString Speaker,Text,Clip; };','static const TMap<FName,TArray<FWorldLine>>& WorldLines()','{',' static const TMap<FName,TArray<FWorldLine>> Lines={']
for k,rows in sorted(d.items()):out.append(' {'+t(k)+', {'+','.join('{'+','.join([t(a),t(b),t(clips.get((a,b),''))])+'}' for a,b in rows)+'}},')
out+=[' };',' return Lines;','}'];inl.write_text('\n'.join(out)+'\n')
print('Story dialogue scenes',len(d),'lines',sum(map(len,d.values())))
