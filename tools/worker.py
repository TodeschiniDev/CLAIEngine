"""A collaborator's worktree ready to build (docs/decisoes/colaboradores.md).

python <main>/tools/worker.py setup   run inside the worktree: configures engine/build using the main checkout's
                               downloaded libraries (.downloads, outside git; no link, so deleting the copy is safe).
"""
import os
import subprocess
import sys

CMAKE = r"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"


def main():
    here = os.path.normpath(subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True).stdout.strip())
    common = subprocess.run(["git", "rev-parse", "--git-common-dir"], capture_output=True, text=True, cwd=here).stdout.strip()
    main_root = os.path.dirname(os.path.abspath(os.path.join(here, common)))
    if os.path.samefile(here, main_root):
        sys.exit("recusado: isto e a pasta principal, nao uma copia de colaborador")
    engine = os.path.join(here, "engine")
    if not os.path.exists(os.path.join(engine, "build", "ALL_BUILD.vcxproj")):
        r = subprocess.run([CMAKE, "-S", ".", "-B", "build", "-DDOWNLOADS=" + os.path.join(main_root, ".downloads").replace(os.sep, "/")], cwd=engine, capture_output=True, text=True, errors="replace")
        if r.returncode:
            sys.exit(r.stdout[-800:] + r.stderr[-800:])
    print("pronto: compile com cmake --build build --config Release --parallel (em engine/)")


if __name__ == "__main__":
    main()
