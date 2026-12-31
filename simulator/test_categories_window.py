"""书库分类胶囊与拼音首字母搜索的真实事件循环回归。 / Library category chips and pinyin-initial search through the real event loop."""
import os
import pathlib
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory() as folder:
    root = pathlib.Path(folder)
    books = root / "books"
    layout = {
        "中国文化": ["论语.txt", "庄子.txt", "道德经.txt"],
        "西方文学": ["悲惨世界.txt", "百年孤独.txt", "战争与和平.txt"],
        "中国历史": ["史记.txt", "资治通鉴.txt", "明朝那些事儿.txt"],
        "物理学": ["时间简史.txt", "物理学的进化.txt", "量子力学史话.txt"],
    }
    for category, names in layout.items():
        d = books / category
        d.mkdir(parents=True)
        for name in names:
            (d / name).write_text("分类测试内容。\n" * 200, encoding="utf-8")
    (books / "三体.txt").write_text("分类测试内容。\n" * 200, encoding="utf-8")
    state = root / "state"
    state.mkdir()

    def run(script, library=books):
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", PN_SIM_LIBRARY_SCRIPT="library," + script)
        result = subprocess.run([sys.argv[1], "--library", str(library), "--state-dir", str(state)], env=env, capture_output=True, text=True, timeout=120)
        assert result.returncode == 0 and "used=0 live=0" in result.stdout, (result.stdout, result.stderr)
        return result.stdout

    # 点“分类”胶囊（第4枚）打开分类弹窗，选“物理学”（拼音排序第1项）后只列该目录的3本书。
    out = run("wait:200,tap:100:187,wait:300,tap:488:483,wait:400,window-close")
    assert "library_page first=悲惨世界.txt count=9" in out, out
    assert "shelf_folder index=1 status=0" in out and "library_page first=量子力学史话.txt count=3" in out, out
    assert "entertainment page" not in out, out
    # 下次进入书库默认就是上次选的分类，无需再次点击。
    out = run("wait:300,window-close")
    assert "library_page first=量子力学史话.txt count=3" in out, out
    # 再点分类胶囊选“全部分类”（第1项）回到全部书库。
    out = run("wait:200,tap:100:187,wait:300,tap:196:483,wait:300,tap:100:187,wait:300,tap:196:483,wait:400,window-close")
    assert out.count("shelf_folder index=0 status=0") >= 1 and "library_page first=悲惨世界.txt count=9" in out, out
    # 搜索入口常驻标题行；输入 s 只列拼音首字母 S 开头的书（史记/时间简史/三体）。
    out = run("wait:200,tap:586:102,wait:300,key:s,wait:200,enter,wait:500,window-close")
    assert "search query=s status=0 count=3" in out and "library_page first=史记.txt count=3" in out, out
    # 搜索 st 命中“三体”。
    out = run("wait:200,tap:586:102,wait:300,key:s,key:t,wait:200,enter,wait:500,window-close")
    assert "search query=st status=0 count=1" in out and "library_page first=三体.txt count=1" in out, out
    # 空书库没有分类时点分类胶囊不会误入已移除的娱乐页。
    empty = root / "empty"
    empty.mkdir()
    out = run("wait:200,tap:100:187,wait:300,tap:460:190,back,wait:200,window-close", empty)
    assert "shelf folder none" in out and "entertainment page" not in out, out
print("categories: folder chips, all-category reset, pinyin-initial search and entertainment removal passed")
