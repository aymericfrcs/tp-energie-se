#!/usr/bin/env python3
"""Lance des versions de julia sous MojitO/S et moyenne les mesures.

Ex. : ./bench.py julia-ref julia-sym julia-sym-omp --n=10 --threads=1,4,18
"""
import argparse, csv, os, re, shlex, statistics, subprocess, sys, time
from pathlib import Path


def lire_mesure(fichier):
    """Totaux d'un fichier mojitos. La 1re ligne sert d'origine : elle n'est pas sommée."""
    lignes = [l.split() for l in Path(fichier).read_text().splitlines() if l.strip()]
    entete = [c.lstrip("#") for c in lignes[0]]
    data = [[float(v) for v in l] for l in lignes[1:] if len(l) == len(entete)]
    if len(data) < 2:
        raise ValueError(f"{fichier} : pas assez d'échantillons")

    def total(prefixe):  # somme aussi les sockets (package-0, package-1, ...)
        cols = [i for i, nom in enumerate(entete) if nom.startswith(prefixe)]
        if not cols:
            raise ValueError(f"{fichier} : colonne '{prefixe}' absente")
        return sum(l[i] for l in data[1:] for i in cols)

    duree = data[-1][0] - data[0][0]
    pkg = total("package") / 1e6  # microjoules -> J
    dram = total("dram") / 1e6
    cycles, instr = total("cpu_cycles"), total("instructions")
    return {"temps_fenetre_s": duree, "energie_J": pkg + dram,
            "energie_package_J": pkg, "energie_dram_J": dram,
            "puissance_W": (pkg + dram) / duree,
            "cycles": cycles, "instructions": instr, "IPC": instr / cycles}


def lancer(mojitos, prog, threads, sortie):
    script = "export LC_ALL=C; TIMEFORMAT='REALTIME %R'; "
    if threads:
        script += f"export OMP_NUM_THREADS={threads}; "
    script += f'time {shlex.quote(str(prog))}; echo "RC $?" >&2; sleep 0.2'
    subprocess.run(["sudo", "-v"], check=True)
    r = subprocess.run(["sudo", mojitos, "-f", "10", "-r", "-p", "cpu_cycles,instructions",
                        "-o", str(sortie), "--", "bash", "-c", script],
                       stderr=subprocess.PIPE, text=True)
    t = re.search(r"REALTIME ([\d.]+)", r.stderr)
    if r.returncode or not t or not re.search(r"^RC 0$", r.stderr, re.M):
        sys.exit(f"Échec de {prog} :\n{r.stderr}")
    return float(t.group(1))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("programmes", nargs="+", help="exécutables julia-<version>")
    p.add_argument("--n", type=int, default=10, help="répétitions (défaut : 10)")
    p.add_argument("--threads", help="ex. 1,4,18 (programmes dont le nom contient 'omp')")
    p.add_argument("--mojitos", default="../mojitos/bin/mojitos")
    p.add_argument("-o", "--csv", default="results.csv")
    args = p.parse_args()
    if args.n < 1:
        p.error("--n doit être >= 1")

    configs = []  # (étiquette, version, exécutable, threads)
    for nom in args.programmes:
        prog = Path(nom).resolve()
        if not os.access(prog, os.X_OK):
            p.error(f"exécutable introuvable : {nom}")
        version = prog.name.removeprefix("julia-")
        liste = args.threads.split(",") if args.threads and "omp" in version else [""]
        for t in liste:
            t = str(int(t)) if t else ""
            configs.append((version + (f"-t{t}" if t else ""), version, prog, t))

    racine = Path("mesures", time.strftime("%Y%m%d-%H%M%S")).resolve()
    resultats = {c[0]: [] for c in configs}
    for i in range(1, args.n + 1):  # ordre alterné : A B C, A B C, ...
        for label, version, prog, threads in configs:
            dossier = racine / label
            dossier.mkdir(parents=True, exist_ok=True)
            sortie = dossier / f"mesure-{label}-{i:02d}.txt"
            print(f"[{i}/{args.n}] {label}", flush=True)
            temps = lancer(args.mojitos, prog, threads, sortie)
            resultats[label].append({"temps_programme_s": temps, **lire_mesure(sortie)})
            time.sleep(1)  # laisse le processeur revenir au repos

    avec_ecart = {"temps_fenetre_s", "temps_programme_s", "energie_J"}
    lignes = []
    for label, version, _, threads in configs:
        runs = resultats[label]
        ligne = {"version": version, "threads": threads, "n": len(runs)}
        for cle in runs[0]:
            valeurs = [r[cle] for r in runs]
            ligne[cle] = round(statistics.mean(valeurs), 4)
            if cle in avec_ecart:
                ligne[cle + "_ecart_type"] = round(
                    statistics.stdev(valeurs) if len(valeurs) > 1 else 0, 4)
        lignes.append(ligne)

    with open(args.csv, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=lignes[0].keys())
        w.writeheader()
        w.writerows(lignes)
    print(f"Résultats : {args.csv}\nDonnées brutes : {racine}")


if __name__ == "__main__":
    main()
