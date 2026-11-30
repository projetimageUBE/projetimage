# ImageAnnotation

**Outil d'annotation d'images et d'augmentation de données en C++ avec Qt, OpenCV et le format YOLO.**

Application graphique modulaire conçue pour constituer, gérer et enrichir des bases d'images annotées destinées à l'apprentissage supervisé.

---

## Aperçu de l'interface

![Capture 1](screenshots/sc1.png)
*sc1.png — Interface d'annotation et gestion des classes*

![Capture 2](screenshots/sc2.png)
*sc2.png — Prévisualisation de l'augmentation et répartition des classes*

![Capture 3](screenshots/sc3.png)
*sc3.png — Résultats et statistiques de génération*

---

## Fonctionnalités principales

### Annotation d'images
* **Navigation fluide :** Chargement d'un dossier d'images complet avec affichage de l'état (*annotée* / *non annotée*) et navigation rapide au clavier.
* **Visualisation avancée :** Zoom et déplacement (*pan*) sur l'image courante pour annoter avec précision.
* **Gestion des classes :** Création et attribution de classes personnalisées.
* **Édition interactive des boîtes englobantes (*bounding boxes*) :** Tracé à la souris, déplacement, redimensionnement et suppression des rectangles d'annotation.

### Sauvegarde et persistance
* **Format YOLO :** Sauvegarde et relecture des annotations au format texte standard YOLO (`classe centre_x centre_y largeur hauteur` normalisés), directement exploitable pour l'entraînement de modèles de détection d'objets.
* **Fiabilité des données :** Rechargement complet des sessions existantes sans perte de travail.

### Augmentation de données
* **Transformations paramétrables :** Génération de plusieurs variantes par image en combinant :
  * Miroir horizontal et vertical
  * Rotation
  * Changement d'échelle et recadrage
  * Variation de luminosité et de contraste
  * Flou gaussien
  * Bruit gaussien ou poivre-et-sel
  * Variation de teinte
* **Cohérence géométrique :** Recalcul automatique des coordonnées des boîtes englobantes après chaque transformation, avec gestion des boîtes sortant partiellement ou totalement du cadre.
* **Aperçu avant génération :** Prévisualisation d'un tirage aléatoire avant de lancer la génération complète de la base.
* **Analyse et exportation :** Génération automatique des ensembles d'entraînement (*train*) et de validation (*val*) selon un pourcentage défini par l'utilisateur, accompagnée d'un fichier récapitulatif et d'un histogramme de répartition des classes.

---

## Architecture logicielle

Le projet repose sur une architecture **modulaire** séparant clairement le modèle de données, le traitement d'images et l'interface graphique :
* **Modèle de données :** Gestion indépendante de la base d'images (`CBaseImages`), des classes et des annotations (`CAnnotation`).
* **Moteur de traitement :** Application des transformations d'images et recalibration des annotations via OpenCV.
* **Interface utilisateur :** Affichage interactif, édition graphique et visualisation statistique sous Qt.

---

## Technologies et bibliothèques

* **Langage :** C++
* **Interface graphique :** [Qt 6](https://www.qt.io/)
* **Traitement d'images :** [OpenCV](https://opencv.org/releases/)
* **Format d'annotation :** YOLO (`.txt`)
