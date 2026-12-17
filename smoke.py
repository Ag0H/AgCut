import ctypes as c, subprocess as sp, time, pathlib, json, tempfile, shutil
u=c.windll.user32
send=u.SendMessageW
send.argtypes=[c.c_void_p,c.c_uint,c.c_size_t,c.c_ssize_t]
u.GetDlgItem.restype=c.c_void_p
def wait(fn):
    for _ in range(150):
        if fn():return
        if '无法' in text(12):raise AssertionError(text(12))
        time.sleep(.1)
    raise AssertionError(text(12))
with tempfile.TemporaryDirectory(dir='.') as tmp:
    src=pathlib.Path(tmp).resolve()/'测试 4比3.mp4'
    shutil.copy('测试 4比3.mp4',src)
    p=sp.Popen(['./AgCut.exe',str(src)])
    try:
        def win():return u.FindWindowW('AgCutWindow',src.name+'  —  AgCut')
        def ctrl(i):return u.GetDlgItem(win(),i)
        def text(i):
            buf=c.create_unicode_buffer(512);u.GetWindowTextW(ctrl(i),buf,512);return buf.value
        wait(lambda: win() and '04.000' in text(11))
        def click(i):send(ctrl(i),245,0,0)
        click(2);wait(lambda: text(11)[6:8]=='01');click(2)
        click(3);assert '01.' in text(10),text(10)
        click(6);time.sleep(.5);click(4);print(text(10))
        send(ctrl(5),0x14e,1,0);send(win(),273,65541,ctrl(5))
        time.sleep(.4); r=(c.c_long*4)();u.GetWindowRect(ctrl(13),r);w,h=r[2]-r[0],r[3]-r[1];print(w,h);assert h>0 and abs(w/h-16/9)<.01
        click(7);wait(lambda:'完成' in text(12));print(text(12))
        out=next(src.parent.glob('*AgCut*.mp4'))
        data=json.loads(sp.check_output(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,display_aspect_ratio:format=duration','-of','json',str(out)]));print(data)
        assert data['streams'][0]['display_aspect_ratio']=='16:9' and data['streams'][1]['codec_name']=='aac' and .85<float(data['format']['duration'])<1.15
    finally:
        if win():u.PostMessageW(win(),16,0,0)
        try:p.wait(2)
        except sp.TimeoutExpired:p.kill();p.wait()
