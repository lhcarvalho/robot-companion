import json, os, pathlib, shlex, subprocess, hashlib, shutil
b=pathlib.Path.cwd()
dst=b/'pcm-gemini-live'
assert hashlib.file_digest(open('tx-silence/pato_conversa_voz_sem_eco.bin','rb'),'sha256').hexdigest()=='c6774de7ddb69548c915440f9e373bbd11b3b71f33e18d7fed0dcbee2b0eed33'
items=json.load(open("compile_commands.json"))
entry=next(x for x in items if x['file'].endswith('/main/pato_wake.c'))
cmd=shlex.split(entry['command'])
tool=pathlib.Path(cmd[0]).parent
def run(*args):
    subprocess.run([str(a) for a in args],check=True)
def gcc(name):
    return tool/('riscv32-esp-elf-'+name)
build_obj=b/'esp-idf/main/CMakeFiles/__idf_main.dir/pato_wake.c.obj'
assert build_obj.is_file()
cmd[cmd.index('-o')+1]=str(dst/'pato_pcm_buffer.c.obj')
cmd[cmd.index('-c')+1]=str(dst/'pato_pcm_buffer.c')
run(*cmd)
cmd += ['-I/tmp/pato-integracao/repo/firmware/bench/pato-wake-pt/managed_components/espressif__cjson/cJSON']
cmd += ["-I/tmp/pato-integracao/idf/components/tcp_transport/include","-I/tmp/pato-integracao/idf/components/esp-tls"]
for name in ('pato_drawing','pato_drawing_panel'):
    cmd[cmd.index('-o')+1]=str(dst/(name+'.c.obj'))
    cmd[cmd.index('-c')+1]=str(dst/(name+'.c'))
    run(*cmd)
cmd[cmd.index('-o')+1]=str(dst/'pato_cloud_voice.c.obj')
cmd[cmd.index('-c')+1]=str(dst/'pato_cloud_voice.c')
run(*cmd)
stt=next(x for x in items if x['file'].endswith('/main/pato_stt.c'))
cc=shlex.split(stt['command'])
cc[cc.index('-o')+1]=str(dst/'pato_stt_fresh.obj')
cc[cc.index('-c')+1]=str(dst/'pato_stt.c')
run(*cc)
run(gcc('objcopy'),'--globalize-symbol','api_key',
    dst/'pato_stt_fresh.obj',dst/'stt-global.obj')
run(gcc('objcopy'),'--redefine-sym','api_key=pato_voice_api_key',dst/'stt-global.obj',dst/'pato_stt.c.obj')
run(gcc('objcopy'),'--redefine-sym','pato_tts_speak=pato_tts_generate_pcm',
    '--redefine-sym','pato_tts_init=pato_tts_engine_init',
    '--redefine-sym','i2s_channel_write=pato_collect_i2s',
    '--redefine-sym','gpio_set_level=pato_defer_amp',
    '--redefine-sym','espeak_SetParameter=pato_approved_rhythm',
    '--redefine-sym','espeak_SetSynthCallback=pato_set_capture_callback',
    'esp-idf/main/CMakeFiles/__idf_main.dir/pato_tts.c.obj',dst/'pato_tts.c.obj')
retained='tx-silence/pato_wake.c.obj'
symbols=subprocess.check_output([gcc('nm'),'-S',retained],text=True)
assert any(row.split()[1:]==['00007500','b','last_eye'] for row in symbols.splitlines())
relocs=subprocess.check_output([gcc('objdump'),'-r',retained],text=True)
assert relocs.count('R_RISCV_CALL_PLT  xQueueReceive\n')==1
assert 'xQueueReceive' in relocs.split('[.text.eyes_task]:',1)[1].split('RELOCATION RECORDS',1)[0]
run(gcc('objcopy'),*[f'--globalize-symbol={sym}' for sym in
    ['lcd_window','lcd_bytes','lcd_color','eyes_status','last_eye','eyes_listening','text_queue']],
    retained,dst/'wake-display-hooks.obj')
run(gcc('objcopy'),'--redefine-sym','xQueueReceive=pato_drawing_screen_receive','--redefine-sym','snprintf=pato_wake_format','--redefine-sym','pato_chat_reply=pato_diag_chat_reply','--redefine-sym','pato_stt_transcribe=pato_timed_transcribe',
    dst/'wake-display-hooks.obj',dst/'pato_wake.c.obj')
with (dst/'reference.S').open('w') as f:
    f.write('.section .rodata.pato_reference,"a",@progbits\n.balign 4\n.global pato_reference_start,pato_reference_end\npato_reference_start:\n.incbin "pcm-gemini-live/reference.pcm"\npato_reference_end:\n')
run(gcc('gcc'),'-c',dst/'reference.S','-o',dst/'reference.c.obj','-march=rv32imafc_zicsr_zifencei','-mabi=ilp32f')
lib=dst/'libmain.a'
shutil.copy2('tx-silence/libmain.a',lib)
run(gcc('ar'),'r',lib,dst/'pato_tts.c.obj',dst/'pato_pcm_buffer.c.obj',dst/'pato_wake.c.obj',dst/'reference.c.obj',dst/'pato_cloud_voice.c.obj',dst/'pato_stt.c.obj',dst/'pato_drawing.c.obj',dst/'pato_drawing_panel.c.obj')
ninja=(b/'host-tools/bin/ninja')
lines=subprocess.check_output([ninja,'-t','commands','pato_wake_pt.elf'],text=True).splitlines()
line=next(x for x in lines if ' -o pato_wake_pt.elf ' in x)
line=line.replace(' -o pato_wake_pt.elf ',' -o pcm-gemini-live/pato_wake_pt.elf ').replace('pato_wake_pt.map','pcm-gemini-live/pato_wake_pt.map').replace('esp-idf/main/libmain.a','pcm-gemini-live/libmain.a')
run('bash','-c',line)
run('/tmp/pato-integracao/.venv/bin/python','-m','esptool','--chip','esp32p4','elf2image','--flash_mode','dio','--flash_freq','80m','--flash_size','16MB','--elf-sha256-offset','0xb0','--min-rev-full','301','--max-rev-full','399','-o',dst/'pato_conversa_gemini_live.bin',dst/'pato_wake_pt.elf')
run('/tmp/pato-integracao/.venv/bin/python','/tmp/pato-integracao/idf/components/partition_table/check_sizes.py','--offset','0x8000','partition','--type','app','partition_table/partition-table.bin',dst/'pato_conversa_gemini_live.bin')
