"""Synthetic text → first PCM, not microphone/speaker latency."""
import getpass, http.client, json, re, sys, time, concurrent.futures
import urllib.request, urllib.parse
def connect(timeout):
 proxy=urllib.parse.urlsplit(urllib.request.getproxies().get("https",""))
 c=http.client.HTTPSConnection(proxy.hostname or "openrouter.ai",proxy.port,timeout=timeout)
 if proxy.hostname: c.set_tunnel("openrouter.ai",443)
 return c
KEY=getpass.getpass("OpenRouter: ")
BASE=sys.argv[1] in ("before","warm-before")
COLD=sys.argv[1]=="before"
QS=["Por que o céu é azul?","Conte uma curiosidade sobre patos.","O que faço num dia de chuva?","Por que o gato ronrona?","Como nasce uma borboleta?"]
SYSTEM0="Você é o Pato, um robô de mesa. Responda em português do Brasil, em até duas frases curtas, sem Markdown. Se não souber, diga isso. Não finja ter ferramentas, internet ao vivo ou acesso físico."
SYSTEM1="Você é o Pato, um robô simpático. Responda em português do Brasil, em até duas frases curtas, sem Markdown ou emojis. Escreva números por extenso e admita quando não souber."
def post(conn,path,payload):
 conn.request("POST","/api/v1/"+path,json.dumps(payload,ensure_ascii=False).encode(),{"Authorization":"Bearer "+KEY,"Content-Type":"application/json","Accept-Encoding":"identity"})
 return conn.getresponse()
def speech(c,phrase,zero):
 go=time.monotonic()
 models=[("fish-audio/s3-pro:free",None,"fish-audio",False),("heygen/heygen-voice-1-turbo:free","nadine","heygen",False),("hexgrad/kokoro-82m","pm_alex","deepinfra/us",True),("google/gemini-3.8-flash-lite-tts","Puck",None,True)] if BASE else [("hexgrad/kokoro-82m","pf_dora","deepinfra/us",True)]
 for model,voice,route,private in models:
  h=c if not COLD else connect(10)
  provider={"data_collection":"deny" if private else "allow","zdr":private}
  if route: provider.update(only=[route],allow_fallbacks=False)
  p=dict(model=model,input=phrase,response_format="pcm",stream_format="audio",provider=provider)
  if voice: p["voice"]=voice
  t=time.monotonic()
  try:
   r=post(h,"audio/speech",p)
   if r.status!=200 or not (r.getheader("Content-Type") or "").startswith("audio/pcm"):
    r.read()
    continue
   first=r.read(1)
   if first:
    now=time.monotonic()
    r.read()
    return dict(tts_ms=round((now-t)*1000),pipeline_ms=round((now-zero)*1000),voice=model,tts_header_cost=r.getheader("X-OpenRouter-Cost"))
  finally:
   if COLD: h.close()
 return dict(tts_error=True)
def run(c,v,question,i,pool,history):
 zero=time.monotonic()
 p=dict(model="mistralai/mistral-small-24b-instruct-2501" if BASE else "google/gemma-4-26b-a4b-it",messages=[dict(role="system",content=SYSTEM0 if BASE else SYSTEM1)]+([] if BASE else history)+[dict(role="user",content=question)],max_tokens=128 if BASE else 150,stream=not BASE,provider=dict(data_collection="deny",zdr=True))
 if not BASE:
  p.update(models=["google/gemma-4-26b-a4b-it","openai/gpt-6-luna"],temperature=.7,reasoning=dict(enabled=False),usage=dict(include=True));p["provider"]["sort"]="latency"
 r=post(c,"chat/completions",p)
 x=dict(i=i,http=r.status,ttft_ms=None,sentence_ms=None)
 if r.status!=200:
  x["err"]=r.read().decode()[:600];return x
 answer=""; task=None; usage={}; first_sentence=None
 if BASE:
  d=json.load(r);answer=d["choices"][0]["message"]["content"];usage=d.get("usage",{});x["model"]=d.get("model")
  x["sentence_ms"]=round((time.monotonic()-zero)*1000)
  task=pool.submit(speech,v,answer,zero)
 else:
  for line in r:
   if not line.startswith(b"data:"): continue
   content=line[5:].strip()
   if content==b"[DONE]":break
   d=json.loads(content)
   if d.get("error"): x["err"]=d["error"];continue
   x["model"]=d.get("model") or x.get("model")
   usage=d.get("usage") or usage
   delta=((d.get("choices") or [{}])[0].get("delta") or {}).get("content")
   if not delta: continue
   if x["ttft_ms"] is None:x["ttft_ms"]=round((time.monotonic()-zero)*1000)
   answer+=delta
   m=re.search(r"(?<=[.!?])\s+|\n",answer[19:])
   if not task and m:
    split=19+m.start()
    first_sentence=answer[:split].strip()
    x["sentence_ms"]=round((time.monotonic()-zero)*1000)
    task=pool.submit(speech,v,first_sentence,zero)
  r.read()
  if answer and not task:
   first_sentence=answer
   x["sentence_ms"]=round((time.monotonic()-zero)*1000)
   task=pool.submit(speech,v,answer,zero)
  if answer: history.extend([dict(role="user",content=question),dict(role="assistant",content=answer)]);del history[:-8]
 x.update(cost=usage.get("cost"),chars=len(answer))
 if task:
  x.update(task.result())
  if not BASE and first_sentence and answer[len(first_sentence):].strip(): speech(v,answer[len(first_sentence):].strip(),zero)
 return x
with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
 c=connect(20)
 v=connect(12)
 history=[]
 for i,q in enumerate(QS,1):
  if COLD: c.close()
  try: print(json.dumps(run(c,v,q,i,pool,history),ensure_ascii=False),flush=True)
  except Exception as e: print(json.dumps(dict(i=i,err=type(e).__name__,message=str(e)[:300])),flush=True);c.close();v.close()
 c.close();v.close()
