# Wird von PlatformIO vor dem Bauen aufgerufen: erzeugt src/webpage.h aus web/index.html
import subprocess

Import("env")  # noqa: F821
subprocess.run([env.subst("$PYTHONEXE"), "tools/gen_pages.py", "device"], cwd=env.subst("$PROJECT_DIR"), check=True)  # noqa: F821
