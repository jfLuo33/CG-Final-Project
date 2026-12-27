"""Build the local Chinese captions and encode frames captured by Campus --film.

python tools/atelier/film.py path/to/film path/to/Campus-Atelier.mp4
Needs FFmpeg with libass + libx264. No network or music sources are used.
"""
import argparse, csv, os, subprocess, unicodedata
from pathlib import Path

FPS=30
HEADER="""[Script Info]
Title: East Campus | SYSU
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 1080
WrapStyle: 2
ScaledBorderAndShadow: yes
YCbCr Matrix: TV.709

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Caption,Microsoft YaHei,38,&H00FFFFFF,&H00FFFFFF,&H00162D2A,&H9A122A21,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1
Style: Block,Arial,34,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,7,0,0,0,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""

def read(path):
    with path.open(encoding='utf-8-sig') as stream:
        return list(csv.DictReader(stream))

def stamp(f):
    cs=round(f*100/FPS)
    return f'{cs//360000}:{cs//6000%60:02}:{cs//100%60:02}.{cs%100:02}'

def extent(text,size):
    return size*sum(1.0 if unicodedata.east_asian_width(c) in ['W','F'] else
                    .28 if c==' ' else .621 for c in text)

def subtitle_file(directory,shots,metrics):
    lines=[]
    def line(layer,a,b,style,text):
        lines.append(f'Dialogue: {layer},{stamp(a)},{stamp(b)},{style},,0,0,0,,{text}')
    def panel(a,b,x,y,w,h,color,alpha=0,fade=(155,210),layer=0):
        lead=r'{\an7\pos(%d,%d)\fad(%d,%d)\p1\1c&H%s&\1a&H%02X&}'%(x,y,*fade,color,alpha)
        line(layer,a,b,'Block',lead+f'm 0 0 l {w} 0 {w} {h} 0 {h}')
    def text(a,b,x,y,value,size,paint='FCFDFD',bold=0,fade=(155,210),tracking=0):
        lead=r'{\an7\pos(%d,%d)\fad(%d,%d)\fs%d\b%d\fsp%.1f\1c&H%s&}'%(
            x,y,*fade,size,bold,tracking,paint)
        line(3,a,b,'Caption',lead+value)
    def block(a,b,x,y,top,title,description='',fade=(155,210),width=None):
        w=width or int(max(248,extent(top,25),extent(title,45),extent(description,27))+66)
        h=156 if description else 112
        panel(a,b,x,y,w,h,'292519',36,fade)
        panel(a,b,x,y,5,h,'7AD2FF',0,fade,1)
        text(a,b,x+28,y+15,top,25,'B7E4E0',1,fade,.63)
        text(a,b,x+27,y+48,title,45,'FAFCFF',1,fade)
        if description:
            text(a,b,x+28,y+107,description,27,'E8EAE4',0,fade)
    for row in shots:
        key=row['clip']
        title=row['title']
        place=row['place']
        detail=row['detail']
        begin=int(row['start'])
        duration=int(row['frames'])
        end=begin+duration
        split=begin+duration//2
        a,b=begin+3,end-3
        if key=='open':
            x,y=76,761
            panel(a,b,x,y,762,235,'282416',34,(400,430))
            panel(a,b,x,y,7,235,'80D6FF',0,(400,430),1)
            text(a,b,x+38,y+26,place,25,'C9EEE3',1,(400,430),3.3)
            text(a,b,x+35,y+69,title,83,'F9FCFA',1,(400,430),2.8)
            text(a,b,x+39,y+174,detail,33,'E7EFEC',0,(400,430),1.5)
        elif key=='plan':
            k=begin+round(duration*.375)
            block(a,k,61,708,'SITE PLAN   /   01','四园白模',fade=(120,0),width=405)
            block(k,b,61,708,'SITE PLAN   /   02','建筑与道路','32 个楼号   ·   17 条通道',fade=(0,165),width=405)
        elif key=='pick':
            switch=begin+round((duration-1)*.31+.4999)
            block(a,switch,636,40,'09   /   交互','读取中心像素的 ID',fade=(110,0),width=580)
            block(switch,b,636,40,'09   /   交互','选中明德园 11 号楼',fade=(0,195),width=580)
            for dx,dy,w,h in [(-24,-2,15,4),(9,-2,15,4),(-2,-24,4,15),(-2,9,4,15)]:
                panel(a,switch+5,960+dx,540+dy,w,h,'95F5FF',0,(135,107),2)
        elif key in ('shadow','lod'):
            values=[r for r in metrics if r['clip']==key]
            for state in (0,1):
                start,stop=(a,split) if not state else (split,b)
                suffix=('关闭','开启')[state]
                if key=='shadow':
                    upper='09   /   阴影映射'
                    headline='实时阴影'+suffix
                    caption='固定机位与光照时间'
                else:
                    upper='09   /   两级 LOD'
                    headline='动态 LOD '+suffix
                    tri=int(next(r['triangles'] for r in values if int(r['lod'])==state))
                    caption=f'主画面绘制  {tri:,}  个三角形'
                block(start,stop,69,854,upper,headline,caption,fade=(0,193) if state else (135,0),width=530)
        elif key=='night':
            block(a,begin+98,69,854,place,title,detail)
        else:
            block(a,min(b,begin+87),69,854,place,title,detail)
    header=HEADER if os.name=='nt' else HEADER.replace('Microsoft YaHei','Noto Sans CJK SC')
    (directory/'captions.ass').write_text(header+'\n'.join(lines)+'\n',encoding='utf-8-sig')

def main():
    cli=argparse.ArgumentParser()
    cli.add_argument('directory',type=Path)
    cli.add_argument('output',type=Path,nargs='?')
    cli.add_argument('--preview',action='store_true',help='check captions on the five-frame storyboard')
    args=cli.parse_args()
    directory=args.directory.resolve()
    shots=read(directory/'shots.csv')
    metrics=read(directory/'metrics.csv')
    total=sum(int(s['frames']) for s in shots)
    assert int(shots[-1]['start'])+int(shots[-1]['frames'])==total
    subtitle_file(directory,shots,metrics)
    print('Timeline:',total,'frames',total/FPS,'seconds')
    if args.preview:
        for num,sample in [(1,2),(2,1),(2,3),(4,2),(10,2),(17,2),(26,1),(26,3),(27,3),(28,1),(28,3)]:
            clip=shots[num-1]
            frame=int(clip['start'])+round((int(clip['frames'])-1)*sample/4.)
            vf=f'scale=1920:1080:flags=lanczos,setpts=PTS+{frame/FPS}/TB,ass=captions.ass'
            subprocess.run(['ffmpeg','-loglevel','error','-nostdin','-y','-i',f'{num:02}-{sample}.jpg',
                            '-vf',vf,'-frames:v','1','-q:v','2',f'preview-{num:02}-{sample}.jpg'],
                           cwd=directory,check=True)
    if args.output is None:
        return
    if len(metrics)!=total or not all(int(r['frame'])==i and (directory/f'{i:05}.jpg').is_file()
                                     for i,r in enumerate(metrics)):
        raise RuntimeError('Render all frames with Campus --film first')
    vf=('scale=1920:1080:flags=lanczos:in_range=full:out_range=tv:out_color_matrix=bt709,'
        'format=yuv420p,ass=captions.ass,fade=t=in:st=0:d=0.4,'
        f'fade=t=out:st={total/FPS-.79:.3f}:d=0.75')
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-nostdin','-y',
        '-framerate',str(FPS),'-i','%05d.jpg','-frames:v',str(total),'-vf',vf,'-an','-c:v','libx264',
        '-threads','6','-crf','16','-preset','medium','-pix_fmt','yuv420p',
        '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
        '-movflags','+faststart','-metadata','title=中山大学东校园 · 四园生活区',
        str(args.output.resolve())],cwd=directory,check=True)

if __name__=='__main__':
    main()
