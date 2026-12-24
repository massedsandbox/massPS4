"""Package compiled TypeScript and generated PHP profile into an offline HTML document."""
import argparse
import json
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--js", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    profile = json.loads(args.profile.read_text(encoding="utf-8-sig"))
    if profile.get("name") != "massPS4" or profile.get("games") != []:
        raise ValueError("Expected offline massPS4 profile with empty library")
    data = json.dumps(profile, ensure_ascii=True).replace("<", "\\u003c")
    script = args.js.read_text(encoding="utf-8").replace("</script", "<\\/script")
    html = ('<!doctype html><html lang="en"><head><meta charset="utf-8">'
            '<meta name="viewport" content="width=device-width,initial-scale=1">'
            '<title>massPS4</title></head><body><script>window.massPS4Profile='
            + data + ';</script><script>' + script + '</script></body></html>')
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(html, encoding="utf-8")

if __name__ == "__main__":
    main()
