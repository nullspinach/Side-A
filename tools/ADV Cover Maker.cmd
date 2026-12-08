@setlocal DisableDelayedExpansion & python -x "%~f0" "%~1" "%~2" "%~3" || pause & goto :eof
"""Nullspinach Side A | Windows launcher and ADV motion-cover converter."""
import io, os, shutil, subprocess, sys, tempfile, threading, queue
from pathlib import Path

FF = shutil.which("ffmpeg") or shutil.which("ffmpeg.exe", path=str(Path(__file__).resolve().parent))
AUDIO = {".mp3", ".wav"}
LIMIT = 12288

IMAGES = {".jpg",".jpeg",".jfif",".png",".bmp",".webp",".avif",".tif",".tiff"}
def still(src):
    return Path(src).suffix.lower() in IMAGES
def output(src, stem):
    dest = Path(stem).with_suffix(".jpg" if still(src) else ".mjpg")
    if dest.absolute() == Path(src).absolute():
        dest = dest.parent / "ADV Covers" / dest.name
    return dest

def paths(video, song):
    if not video:
        raise ValueError("Choose a video or image first.")
    v = Path(video).absolute()
    if not v.is_file() or v.suffix.lower() in AUDIO:
        raise ValueError("Choose a video or image file.")
    stem = v
    if song:
        stem = Path(song).absolute()
        if not stem.is_file() or stem.suffix.lower() not in AUDIO:
            raise ValueError("Choose an MP3 or WAV song, or clear the song field.")
    return v, output(v,stem)

def run(args):
    if not FF:
        raise RuntimeError("FFmpeg is missing. Put ffmpeg.exe next to this script or add it to PATH.")
    result = subprocess.run([FF, "-nostdin", "-hide_banner", "-loglevel", "error", *args],
                            capture_output=True, creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
    if result.returncode:
        raise RuntimeError(result.stderr.decode("utf-8","replace").strip()[-480:] or "FFmpeg could not read the video.")
    return result.stdout

def filt(fit):
    scale = "scale=84:84:force_original_aspect_ratio="
    return (scale + ("decrease:flags=lanczos,pad=84:84:(ow-iw)/2:(oh-ih)/2:black" if fit
                    else "increase:flags=lanczos,crop=84:84") + ",setsar=1")

def check(path):
    # Split on exactly the same JPEG end marker used by the ADV's 12 KiB reader.
    buf = b""
    largest = frames = 0
    with path.open("rb") as f:
        while True:
            chunk = f.read(65536)
            if not chunk:
                break
            pieces = (buf + chunk).split(b"\xff\xd9")
            buf = pieces.pop()
            for frame in pieces:
                if not frame.startswith(b"\xff\xd8"):
                    raise ValueError("Broken JPEG stream.")
                i = 2
                while i+4 <= len(frame) and frame[i] == 255 and frame[i+1] not in (0xc0,0xda):
                    length = int.from_bytes(frame[i+2:i+4],"big")
                    if length < 2:
                        raise ValueError("Invalid JPEG header.")
                    i += length + 2
                if frame[i:i+2] != b"\xff\xc0" or frame[i+4:i+10] != b"\x08\x00T\x00T\x03":
                    raise ValueError("Expected an 84 x 84 baseline JPEG.")
                largest = max(largest, len(frame)+2)
                frames += 1
            if len(buf) > 1048576:
                raise ValueError("Invalid video frame.")
    if buf or not frames:
        raise ValueError("No complete frames. Check the start time and clip length.")
    return frames, largest

def convert(video, song="", start=0, duration=0, fit=False):
    v, dest = paths(video, song)
    if dest.exists():
        raise FileExistsError("Cover already exists. Move or rename it first.\n" + str(dest))
    if start < 0 or duration < 0:
        raise ValueError("Use zero or positive times.")
    image = still(v)
    if image:
        start, duration = 0, 0
    dest.parent.mkdir(exist_ok=True)
    fd, name = tempfile.mkstemp(prefix=".ns-", suffix=dest.suffix, dir=dest.parent)
    os.close(fd)
    temp = Path(name)
    try:
        for q in (4, 7, 12):
            run(["-y", *(["-ss", str(start)] if start else []), "-i", str(v), *(["-t",str(duration)] if duration else []),
                 "-map","0:V:0","-an","-sn","-dn","-map_metadata","-1",
                 *(["-frames:v","1"] if image else []),
                 "-vf",("" if image else "fps=10,")+filt(fit)+",format=yuvj420p",
                 "-c:v","mjpeg","-huffman","default","-q:v",str(q),"-f","mjpeg",str(temp)])
            frames, largest = check(temp)
            if image and frames != 1:
                raise ValueError("Image conversion should generate one JPEG.")
            if largest <= LIMIT:
                break
        else:
            raise ValueError("A frame exceeds the ADV's 12 KiB limit.")
        run(["-xerror","-f","mjpeg","-i",str(temp),"-f","null","-"])
        # Windows rename refuses to replace a destination created during encoding.
        if dest.exists():
            raise FileExistsError(str(dest))
        temp.rename(dest)
        return dest, frames, largest
    finally:
        temp.unlink(missing_ok=True)

def gui(video="", song=""):
    import tkinter as tk
    from tkinter import filedialog, messagebox
    root = tk.Tk()
    root.title("Nullspinach  /  ADV Cover Maker")
    bg, pane, lime, white, muted = "#0c1010","#1c2824","#d5ff3f","#f6f5df","#a8b7ad"
    root.configure(bg=bg, padx=22, pady=20)
    root.minsize(650, 370)
    root.columnconfigure(0,weight=1)
    root.option_add("*Font","{Segoe UI} 10")
    v,s = tk.StringVar(value=video),tk.StringVar(value=song)
    start, length = tk.StringVar(value="0"),tk.StringVar(value="0")
    fit = tk.BooleanVar()
    note = tk.StringVar()
    result = queue.Queue()
    def label(text,row,col=0,color=white,**kw):
        widget = tk.Label(root,text=text,bg=bg,fg=color,anchor="w",**kw)
        widget.grid(row=row,column=col,sticky="ew",pady=(6,2))
        return widget
    def button(parent,title,cmd,accent=False):
        return tk.Button(parent,text=title,command=cmd,relief="flat",bd=0,padx=12,pady=6,
                         cursor="hand2",bg=lime if accent else pane,fg=bg if accent else white,
                         activebackground=white,activeforeground=bg)
    def field(parent,var,width):
        return tk.Entry(parent,textvariable=var,width=width,fg=white,bg=pane,insertbackground=lime,
                        relief="flat",highlightthickness=1,highlightbackground="#30463c",highlightcolor=lime)
    label("NULLSPINACH   /   COVER MAKER",0,color=lime,font=("Segoe UI",16,"bold"))
    label("SIDE A     84 x 84     10 FPS",1,color=muted)
    def choose(is_song):
        types=[("Music","*.mp3 *.wav")] if is_song else [("Videos and images","*.mp4 *.mov *.webm *.mkv *.avi *.m4v *.gif *.mjpg *.jpg *.jpeg *.jfif *.png *.bmp *.webp *.avif *.tif *.tiff")]
        path=filedialog.askopenfilename(title="Select a song" if is_song else "Select a video or image",filetypes=types+[("All files","*.*")])
        if path:
            (s if is_song else v).set(path)
            if not is_song: preview()
    for i,(text,var) in enumerate([("Video to MJPG   /   Image to JPG",v),("Song (optional)   /   Match an MP3 or WAV filename",s)]):
        row=2+i*2
        label(text,row)
        box=tk.Frame(root,bg=bg)
        box.grid(row=row+1,column=0,sticky="ew",padx=(0,16))
        box.columnconfigure(0,weight=1)
        field(box,var,38).grid(row=0,column=0,sticky="ew",ipady=6)
        button(box,"Browse",lambda i=i:choose(i)).grid(row=0,column=1,padx=(5,0))
        if i: button(box,"Clear",lambda:s.set("")).grid(row=0,column=2,padx=(5,0))
    preview_box=tk.Canvas(root,width=168,height=168,highlightthickness=0,bg=pane)
    preview_box.grid(row=1,column=1,rowspan=6,sticky="ne",pady=(8,0))
    settings=tk.Frame(root,bg=bg)
    settings.grid(row=6,column=0,sticky="w",pady=(14,4))
    for i,(name,var) in enumerate([("Start (s)",start),("Length (s)",length)]):
        tk.Label(settings,text=name,fg=white,bg=bg).grid(row=0,column=2*i)
        field(settings,var,5).grid(row=0,column=2*i+1,ipady=4,padx=(5,10))
    tk.Checkbutton(settings,text="Fit whole frame",variable=fit,command=lambda:preview(),fg=white,bg=bg,
                   selectcolor=pane,activebackground=bg,activeforeground=white).grid(row=0,column=4)
    hint=label("",7,color=muted)
    dest_label=label("",8,color=lime,wraplength=610,justify="left",textvariable=note)
    dest_label.grid_configure(columnspan=2,pady=(10,8))
    def update(*args):
        name=s.get() or v.get()
        image=still(v.get())
        for item in settings.winfo_children():
            if isinstance(item,tk.Entry):
                item.configure(state="disabled" if image else "normal")
        hint.config(text="Still JPG   /   84 x 84 pixels. Select a song to match its name." if image else "MJPG loop   /   Length 0 uses the rest of the video. Default crop fills the square.")
        note.set("Pick a video or image, then optionally select its song." if not v.get() or not Path(name).name else "Output   "+str(output(v.get(),name)))
    for var in (v,s):var.trace_add("write",update)
    def preview():
        preview_box.delete("all")
        try:
            if not v.get():raise ValueError("Choose a video")
            src,_=paths(v.get(),"")
            data=run([*(["-ss",str(int(start.get()))] if not still(src) and int(start.get()) else []),"-i",str(src),"-map","0:V:0","-frames:v","1",
                      "-vf",filt(fit)+",scale=168:168:flags=neighbor","-c:v","png","-f","image2pipe","pipe:1"])
            preview_box.img=tk.PhotoImage(data=data,format="png")
            preview_box.create_image(0,0,anchor="nw",image=preview_box.img)
        except Exception:
            preview_box.create_text(84,84,text="Video or image" if not v.get() else "No preview",fill=muted)
    def worker(args):
        try: result.put(convert(*args))
        except Exception as e:result.put(e)
    def finish():
        try: out=result.get_nowait()
        except queue.Empty:
            root.after(120,finish)
            return
        create.config(state="normal",text="Make cover")
        root.protocol("WM_DELETE_WINDOW",root.destroy)
        if isinstance(out,Exception):
            update()
            messagebox.showerror("Could not create cover",str(out))
        else:
            path,count,_=out
            note.set("Saved   "+str(path))
            summary="Still cover  /  84 x 84 JPG" if path.suffix==".jpg" else f"MJPG  /  {count/10:g} seconds  /  {count} frames"
            if messagebox.askyesno("Cover ready",f"{path.name}\n{summary}\n\nOpen the output folder?"):
                os.startfile(str(path.parent))
    def go():
        try:
            args=(v.get(),s.get(),0 if still(v.get()) else int(start.get()),0 if still(v.get()) else int(length.get()),fit.get())
        except ValueError:
            messagebox.showerror("Check times","Enter whole seconds, such as 0 or 8.")
            return
        create.config(state="disabled",text="Converting...")
        root.protocol("WM_DELETE_WINDOW",lambda:messagebox.showinfo("Converting","Let the cover finish before closing."))
        threading.Thread(target=worker,args=(args,),daemon=True).start()
        root.after(120,finish)
    button(root,"Refresh preview",preview).grid(row=9,column=0,sticky="w")
    create=button(root,"Make cover",go,True)
    create.grid(row=9,column=1,sticky="ew")
    update()
    root.after(80,preview)
    root.mainloop()

if __name__=="__main__":
    args=[a for a in sys.argv[1:] if a]
    quick="--quick" in args
    files=[a for a in args if a!="--quick"]
    vids=[a for a in files if Path(a).suffix.lower() not in AUDIO]
    songs=[a for a in files if a not in vids]
    if len(vids)>1 or len(songs)>1:
        sys.exit("Select one video or image and optionally one MP3 or WAV.")
    pair=((vids or [""])[0],(songs or [""])[0])
    if quick:
        path,count,largest=convert(*pair)
        print(f"Saved {path} | {count} frames | largest {largest} bytes")
    else:
        gui(*pair)
