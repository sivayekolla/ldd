savedcmd_/home/siva/Desktop/2_in_1/hello_2.mod := printf '%s\n'   hello_2.o | awk '!x[$$0]++ { print("/home/siva/Desktop/2_in_1/"$$0) }' > /home/siva/Desktop/2_in_1/hello_2.mod
