---
name: bowel
description: "When a network request from this machine cannot connect directly or is very slow (git clone/pull/push, curl, wget, npm/pnpm/yarn/pip/uv/cargo/go installs, gh, Hugging Face, Docker pulls, SSH to GitHub, downloading large files, any URL that times out, resets, gives a TLS/EOF error, or takes more than a few seconds), retry it through the Bowel proxy at http://127.0.0.1:7899. Not for localhost, LAN or Tailscale hosts."
---

# Bowel proxy (use when direct is broken or slow)

Bowel (mihomo) listens on **`127.0.0.1:7899`** — one mixed port that speaks HTTP proxy and SOCKS5
(`http://127.0.0.1:7899`, `socks5h://127.0.0.1:7899`). Its desktop system proxy is on for GUI apps,
but terminal commands ignore that unless told to use it.

**Rule: try direct first (with a short timeout). If it fails — timeout, reset, `unexpected eof`,
connection refused, DNS error — or is very slow (over ~5 s), immediately retry that one command
through the proxy. Never set proxy variables for the whole session; only for the command that needs it.**

Bowel is in **rule mode**: a proxied request still goes where Bowel's rules say — CN sites, LAN and
`aur.archlinux.org` leave directly, GitHub/npm/PyPI/crates/Docker/… take the Dev route to a node,
OpenAI/Claude the AI route, and anything unmatched the "Other" route. So using the proxy is safe and
does not send everything through the VPN.

## Check Bowel is up

```bash
bowel health || bowel on        # health exits 0 when the core is running and 7899 answers
bowel status                    # mode, takeover, port, routes
```

If it is down and `bowel on` does not start it: `bowel daemon &`.

## Per-command use

Environment variables for **one** command (works for git, curl, wget, gh, cargo, go, node, uv, …):

```bash
env http_proxy=http://127.0.0.1:7899 https_proxy=http://127.0.0.1:7899 all_proxy=socks5h://127.0.0.1:7899 \
    no_proxy=localhost,127.0.0.1,::1 <command>
```

| Tool | Command |
| --- | --- |
| curl | `curl -x http://127.0.0.1:7899 <url>` (or `-x socks5h://127.0.0.1:7899`) |
| wget | `wget -e use_proxy=yes -e https_proxy=http://127.0.0.1:7899 <url>` |
| git (https) | `git -c http.proxy=http://127.0.0.1:7899 clone <url>` or the `env …` prefix |
| git (long-lived, one host) | `git config --global http.https://github.com/.proxy http://127.0.0.1:7899` |
| ssh (git@github.com) | `ssh -o ProxyCommand='socat - PROXY:127.0.0.1:%h:%p,proxyport=7899' git@github.com` (`nc`/`ncat` are not installed; `socat` is) |
| npm / pnpm / yarn | `npm_config_proxy=http://127.0.0.1:7899 npm install` (env `https_proxy` also works) |
| pip | `pip install --proxy http://127.0.0.1:7899 <pkg>` |
| uv | `env https_proxy=http://127.0.0.1:7899 uv pip install <pkg>` |
| cargo | `env https_proxy=http://127.0.0.1:7899 cargo fetch|build|install` |
| go | `env http_proxy=http://127.0.0.1:7899 https_proxy=http://127.0.0.1:7899 go install …` (and `GOPROXY=https://proxy.golang.org,direct`) |
| node `fetch` | `NODE_USE_ENV_PROXY=1 HTTPS_PROXY=http://127.0.0.1:7899 node script.js` |
| gh | `env https_proxy=http://127.0.0.1:7899 gh <cmd>` |

For Docker pulls the daemon needs the proxy in `~/.docker/config.json` (`"proxies": {"default": {"httpProxy": "http://127.0.0.1:7899", "httpsProxy": "http://127.0.0.1:7899", "noProxy": "localhost,127.0.0.1"}}`), not the CLI env.

## Verify and continue

```bash
# speed / status of one URL through the proxy
curl -x http://127.0.0.1:7899 -sS -o /dev/null -w '%{http_code} %{time_total}s\n' https://github.com
# where Bowel sent it
bowel conns --json | grep -m1 -A2 '"host": "github.com"'   # route, node, chain
```

Once the proxied attempt works, keep using the same per-command form for the rest of that job
(the next `git fetch`, `curl`, install …). Do not write proxy settings into Pi's environment or into
global config files unless the person asks for it.

## When many things are broken

If several unrelated commands all fail or crawl, ask before switching Bowel's **TUN** on
(`bowel tun on` captures every process's traffic and applies the same rules; undo with `bowel tun off`).
Prefer the per-command proxy above.
