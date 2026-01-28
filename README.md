# Projet Implémentation Fatah & Ilyes 



# Documentation utilisateur - TUTO


## I. Préaumbule 

### I.1 Contexte et objectifs du projet

### I.2 Matériel et software Pré requis

 - PC avec ubutnu 24.04 et ros2/jazzy d'installé
 - Raspberry Pi 3b+ avec ubutnu 24.04 et ros2/jazzy/server d'installé
 - Module Grove Base Hat pour Raspberry Pi 3B+ et 4B
 - Commande I2C de 2 moteurs CC Grove
 - Module IMU 9 DOF Grove

 Pour de plus amples informations sur le matériel, veuillez vous réferez au pdf : Documenation Technique Maquette

### I.3 Cablage

Veuillez vous réferez au cablage sur la photo ci-dessus.

### I.4 Structure des dossiers

Vous devez copier le dépôt gitlab sur votre ordinateur avec :

git clone https://gitlabsu.sorbonne-universite.fr/Ilyes.Elotreuch/projet-implementation-fatah-ilyes.git

### I.5 Installation sur votre ordinateur

Deux workspace ros2 sont à votre disposition : 

    - ws_implem : contient les noeuds à lancer sur votre ordinateur
    - ws_implem_pi : contient les noeuds à lancer sur votre Raspberry Pi

Pour copier ce dernier sur votre Raspberry Pi, connectez vous sur le même réseau (cf [ce_lien](https://ubuntu.com/download/raspberry-pi)), puis copiez depuis votre ordinateur : scp -r ws_implem_pi  nom_utilisateur@adresse_ip:/home/ubuntu/


### I.6 Architecture du code

#### I.6.1 Architecture du code - Robot - Boussole

#### I.6.2 Architecture du code - Robot - Caméra




## II. Utilisation - Robot - Boussole

Etape 1 : 

Etape 2 : 


## III. Utilisation - Robot - Caméra

Etape 1 : 

Etape 2 : 




## Getting started

To make it easy for you to get started with GitLab, here's a list of recommended next steps.

Already a pro? Just edit this README.md and make it your own. Want to make it easy? [Use the template at the bottom](#editing-this-readme)!

## Add your files

- [ ] [Create](https://docs.gitlab.com/ee/user/project/repository/web_editor.html#create-a-file) or [upload](https://docs.gitlab.com/ee/user/project/repository/web_editor.html#upload-a-file) files
- [ ] [Add files using the command line](https://docs.gitlab.com/topics/git/add_files/#add-files-to-a-git-repository) or push an existing Git repository with the following command:

```
cd existing_repo
git remote add origin https://gitlabsu.sorbonne-universite.fr/Ilyes.Elotreuch/projet-implementation-fatah-ilyes.git
git branch -M main
git push -uf origin main
```


## Authors and acknowledgment
Show your appreciation to those who have contributed to the project.

## License
For open source projects, say how it is licensed.

## Project status
If you have run out of energy or time for your project, put a note at the top of the README saying that development has slowed down or stopped completely. Someone may choose to fork your project or volunteer to step in as a maintainer or owner, allowing your project to keep going. You can also make an explicit request for maintainers.
