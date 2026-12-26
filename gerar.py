import urllib.request, json, os, re, time

USER = "guguualvesdearaujoo18-arch"
REPO = "ps4-ports"
CDN_BASE = "https://" + USER + ".github.io/" + REPO
HEADERS = {"User-Agent": "PS4-Ports-Sync", "Authorization": "token " + os.environ["GH_TOKEN"]}

def get_json(url):
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=20) as r:
        return json.loads(r.read().decode("utf-8"))

host_api = "api." + "github.com"
host_raw = "raw." + "githubusercontent.com"

repos = {
    "Sonic-Mania-Decompilation/Sonic-Mania-Decompilation",
    "rubberduckycooly/Sonic-1-2-2013-Decompilation",
    "rubberduckycooly/Sonic-CD-11-Decompilation",
    "Sergey-Anisimov/sonic3air-ps4",
    "Graber-Dev/re3-ps4",
    "Graber-Dev/reVC-ps4",
    "Graber-Dev/OpenLara-ps4",
    "isage/nxengine-evo-ps4",
    "isage/devilutionX-ps4",
    "isage/eduke32-ps4",
    "isage/chocolate-doom-ps4",
    "isage/quakespasm-ps4",
    "isage/sm64-port-ps4",
    "miowe/sm64coopdx-ps4",
    "Nazky/UMG",
    "turnier111/Angry-Birds-Epic-PS4-PORT",
    "KSOFCCS/FunkinNative",
    "fatzyk/nfsu2ps4",
    "EmilBytee/Touhou-PS4",
    "AndrewatZ2/xash3d-ps4-port",
    "bielstar123-source/stremio-ps4-native",
    "felipebascurto/caliza",
    "esga1124-sudo/Saeko-PS4-Port",
    "Graber-Dev/Cannonball-ps4",
    "Graber-Dev/OpenJazz-ps4",
    "Graber-Dev/Julius-ps4",
    "Graber-Dev/Augustus-ps4",
    "Graber-Dev/Dhewm3-ps4",
    "Graber-Dev/ioq3-ps4",
    "Graber-Dev/ScummVM-ps4",
    "Graber-Dev/RetroArch-ps4",
    "isage/dhewm3-ps4",
    "isage/vcmi-ps4",
    "isage/gemrb-ps4",
    "isage/fheroes2-ps4",
    "isage/corsixth-ps4",
    "isage/openxcom-ps4",
    "isage/opentyrian-ps4"
}

listas_md = [
    "https://" + host_raw + "/CaptainTuckerRvB/PS4-Native-Ports-Recomps-Emulators-Apps-Directory/main/docs/native-ports.md",
    "https://" + host_raw + "/CaptainTuckerRvB/PS4-Native-Ports-Recomps-Emulators-Apps-Directory/main/docs/recomps.md",
    "https://" + host_raw + "/CaptainTuckerRvB/PS4-Native-Ports-Recomps-Emulators-Apps-Directory/main/docs/emulators.md",
    "https://" + host_raw + "/CaptainTuckerRvB/PS4-Native-Ports-Recomps-Emulators-Apps-Directory/main/docs/apps.md",
    "https://" + host_raw + "/Nazky/PS4-Ports-List/main/README.md",
    "https://" + host_raw + "/Official-PS4-Ports/PS4-Ports-List/main/README.md"
]
for u in listas_md:
    try:
        txt = urllib.request.urlopen(u, timeout=15).read().decode("utf-8", errors="ignore")
        for m in re.findall(r"github\.com/([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+)", txt):
            repos.add(m.rstrip("/"))
    except Exception:
        pass

reddit_host = "www." + "reddit.com"
reddit_feeds = [
    "https://" + reddit_host + "/r/ps4homebrew/new/.rss?limit=100",
    "https://" + reddit_host + "/r/ps4homebrew/search.rss?q=port+github&restrict_sr=on&sort=new&limit=100",
    "https://" + reddit_host + "/r/ps4homebrew/search.rss?q=recompiled+github&restrict_sr=on&sort=new&limit=100",
    "https://" + reddit_host + "/r/ps4homebrew/search.rss?q=pkg+github&restrict_sr=on&sort=new&limit=100"
]
for rf in reddit_feeds:
    try:
        req = urllib.request.Request(rf, headers={"User-Agent": "Mozilla/5.0 (compatible; PS4PortsRadar/1.0)"})
        txt = urllib.request.urlopen(req, timeout=15).read().decode("utf-8", errors="ignore")
        for m in re.findall(r"github\.com/([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+)", txt):
            repos.add(m.rstrip("/"))
        time.sleep(1.0)
    except Exception:
        pass

autores = [
    "iHaiDeeZ", "Graber-Dev", "isage", "Nazky", "LightningMods",
    "bucanero", "Lapy055", "fgsfdsfgs", "hippie68", "Sleirsgoevy",
    "OpenOrbis", "master-s", "m0rph3us1987", "Sistro", "ctn123",
    "Scene-Collective", "PS4-Homebrew", "GoldHEN", "Al-Azif",
    "ChendoChap", "zecoxao", "illusion0001", "orbisdev", "ps4dev",
    "Markus95", "Opoisso893", "Backporter", "miowe", "turnier111", "fatzyk"
]
for autor in autores:
    try:
        for page in (1, 2):
            u_url = "https://" + host_api + "/users/" + autor + f"/repos?per_page=100&page={page}"
            lista_repos = get_json(u_url)
            if not isinstance(lista_repos, list) or len(lista_repos) == 0:
                break
            for item in lista_repos:
                repos.add(item["full_name"])
            time.sleep(0.2)
    except Exception:
        pass

queries = [
    "ps4+port+pkg", "ps4+homebrew+game", "orbis+port",
    "ps4+decompilation", "ps4+recompiled", "ps4+emulator+pkg",
    "ps4+sonic", "ps4+mario", "ps4+doom", "ps4+gta",
    "ps4+openbor", "ps4+sdl2", "ps4+unity+homebrew",
    "ps4+godot", "ps4+quake", "ps4+zelda", "ps4+rpg",
    "orbisdev+game", "openorbis+game", "ps4+homebrew+pkg",
    "ps4+native+port", "ps4+game+port", "orbis+pkg",
    "ps4+retroarch", "ps4+mame", "ps4+nes", "ps4+snes",
    "ps4+gba", "ps4+psp", "ps4+ps1", "ps4+ps2", "ps4+n64"
]
for q in queries:
    for page in (1, 2):
        try:
            search_url = "https://" + host_api + "/search/repositories?q=" + q + f"&sort=stars&per_page=100&page={page}"
            data = get_json(search_url)
            items = data.get("items", [])
            if not items:
                break
            for item in items:
                repos.add(item["full_name"])
            time.sleep(0.45)
        except Exception:
            break

fpkgi_data = {}
seen_urls = set()
idx = 1
ignorar_plataforma = ("ps3", "ps5", "vita", "psp", "switch", "3ds", "wiiu")

for repo in sorted(repos):
    if repo.lower().startswith(USER.lower()) or "captaintuckerrvb" in repo.lower():
        continue
    try:
        api_url = "https://" + host_api + "/repos/" + repo + "/releases?per_page=10"
        releases = get_json(api_url)
        if not isinstance(releases, list) or len(releases) == 0:
            continue

        repo_clean = repo.split("/")[-1].replace("-", " ").replace("_", " ").strip()

        for rel in releases[:3]:
            version = rel.get("tag_name", "1.00").lstrip("v")
            rel_date = rel.get("published_at", "2025-01-01")[:10]
            pkgs_no_release = [
                a for a in rel.get("assets", [])
                if a["name"].lower().endswith(".pkg")
            ]

            for asset in pkgs_no_release:
                fname = asset["name"].lower()
                if any(p in fname for p in ignorar_plataforma) and "ps4" not in fname and "orbis" not in fname:
                    continue

                pkg_url = asset["browser_download_url"]
                if pkg_url in seen_urls:
                    continue
                seen_urls.add(pkg_url)

                pkg_bytes = int(asset["size"])
                if len(pkgs_no_release) > 1:
                    title = asset["name"][:-4].replace("-", " ").replace("_", " ").strip()
                else:
                    title = repo_clean

                tid = f"PORT{idx:05d}"
                fpkgi_data[pkg_url] = {
                    "title_id": tid,
                    "region": "ALL",
                    "name": title,
                    "version": version,
                    "release": rel_date,
                    "size": pkg_bytes,
                    "min_fw": "5.05",
                    "cover_url": f"{CDN_BASE}/icon0.png"
                }
                idx += 1
    except Exception:
        pass

print(f"Total maximo de pacotes PS4 encontrados: {len(fpkgi_data)}")
payload = {"DATA": fpkgi_data}

with open("HOMEBREW.json", "w", encoding="utf-8") as f:
    json.dump(payload, f, indent=2, ensure_ascii=False)

with open("fpkgi.json", "w", encoding="utf-8") as f:
    json.dump(payload, f, indent=2, ensure_ascii=False)
    
