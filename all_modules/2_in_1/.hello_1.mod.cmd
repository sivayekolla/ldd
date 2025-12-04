savedcmd_/home/siva/Desktop/2_in_1/hello_1.mod := printf '%s\n'   hello_1.o | awk '!x[$$0]++ { print("/home/siva/Desktop/2_in_1/"$$0) }' > /home/siva/Desktop/2_in_1/hello_1.mod
