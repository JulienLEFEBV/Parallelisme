import subprocess

subprocess.run(["./Ex2",str(0)])
for i in range(1,9):
    print("Nb Thread : "+str(i))
    for j in range(1,4):
        subprocess.run(["./Ex2",str(j),str(i)])

