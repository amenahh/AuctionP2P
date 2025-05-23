# Script pour synchroniser les fichiers entre mon rep local et lulu
#!/bin/bash
rsync -avz -e ssh ./ mushtaq@lulu:/info/nouveaux/mushtaq/Bureau/auction/