# Fournaise : notes de conception

**But.** Faire chauffer une PS4 (fat, Slim, Pro) capable de lancer des homebrews après une
réparation (pâte thermique, ventilateur, nettoyage) et dire si elle tient : pas d'erreur
de calcul, pas d'erreur mémoire, température sous un seuil, pas de plantage.

**Périmètre.** Consoles ouvertes aux homebrews uniquement. Trois .pkg distincts : fat,
Slim, Pro.

**Approches envisagées.**
1. *Rendu logiciel seul* (sceVideoOut) : simple et sûr, mais ne charge pas la puce graphique,
   qui est la première source de chaleur. Écarté comme mode principal, gardé en secours.
2. *OpenGL ES via Piglet + shaders compilés à la volée* : demande des modules système
   modifiés. Écarté.
3. *Piglet + shaders précompilés du système* (retenu). Limite : uniquement des plans
   texturés, donc la charge graphique est faite de grands plans translucides empilés
   (remplissage d'écran), dont le nombre s'adapte tout seul.

**Fonctionnement.** Menu → test complet / CPU / GPU / RAM, durée 5-15-30-60 min, seuil
d'arrêt réglable. Pendant le test : température (actuelle, max, courbe), images/s, charge
GPU, itérations et erreurs CPU, Mo testés et erreurs RAM. Arrêt automatique au seuil.
Écran final avec verdict. Journal écrit toutes les 10 s sur USB (sinon /data), pour garder
une trace même si la console se coupe.

**Choix.** Seuil par défaut 85 °C, à étalonner sur une console saine. RAM : test partiel
(~1 Go), pas un test complet des 8 Go. Les trois .pkg partagent le même code ; seuls
changent l'identifiant, le titre et la charge de départ.

**État.** Compilé et empaqueté, logique testée sur PC ; pas encore lancé sur console.
