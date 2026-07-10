# Calendrier du Stage (4 Semaines)

## Semaine 1 : Installation & Découverte
*Objectif : Mettre en place l'environnement et en comprendre l'architecture globale.*

- **Jour 1 :** Accueil, présentation de Docodify et du sujet. Installation de Docker et Git.
- **Jour 2 :** Clone du dépôt. Déploiement de l'environnement via `docker compose`.
- **Jour 3 :** Vérification du bon fonctionnement des conteneurs. Lecture du `README.md`.
- **Jour 4 :** Étude de l'architecture OT/IT. Compréhension du rôle de chaque service (Node-RED, Mosquitto, Telegraf, InfluxDB, Grafana).
- **Jour 5 :** Point d'étape avec le tuteur. Validation de l'environnement local.

*Livrable S1 : Environnement Docker fonctionnel sur le poste du stagiaire.*

## Semaine 2 : Exploration des Données
*Objectif : Suivre le flux de données de la source jusqu'à la base de données.*

- **Jour 1 :** Découverte de MQTT. Utilisation du Client MQTT Web pour observer les flux.
- **Jour 2 :** Analyse de la convention de nommage des topics (`usine/+/taux_piece_min`).
- **Jour 3 :** Connexion à Grafana. Découverte de la notion de "Timeseries" et de requêtes InfluxDB simples.
- **Jour 4 :** Prise en main basique de l'interface Node-RED. Repérage des nœuds Inject, Function et MQTT Out.
- **Jour 5 :** Point d'étape hebdomadaire. Explication du mécanisme de pont opéré par Telegraf.

*Livrable S2 : Compréhension bout-en-bout validée oralement. Premiers commits Git (ex: création de sa propre branche).*

## Semaine 3 : Modification de la Source (OT)
*Objectif : Intervenir sur l'automate simulé pour enrichir les données.*

- **Jour 1 :** Modification de la cadence de production d'une ligne dans Node-RED.
- **Jour 2 :** Ajout d'une notion de "cumul" (nombre total de pièces produites depuis le démarrage) dans le nœud "Calcul Taux".
- **Jour 3 :** Création d'un nouveau topic MQTT pour publier ce cumul (`usine/ligneX/cumul`).
- **Jour 4 :** Tests de publication et vérification via le Client MQTT Web.
- **Jour 5 :** Point d'étape. Résolution de bugs éventuels.

*Livrable S3 : Flow Node-RED mis à jour et versionné sur Git.*

## Semaine 4 : Enrichissement de la Supervision (IT) & Restitution
*Objectif : Exploiter les nouvelles données et préparer la soutenance.*

- **Jour 1 :** Modification de `telegraf.conf` (si nécessaire) pour ingérer la nouvelle métrique de cumul.
- **Jour 2 :** Dans Grafana, utilisation des "Widgets à configurer" pour afficher les cumuls et créer une alerte visuelle (jauge ou couleur conditionnelle).
- **Jour 3 :** Mise à jour du `README.md` pour documenter les nouveaux topics et widgets.
- **Jour 4 :** Préparation des slides de la soutenance (architecture, difficultés rencontrées, démo prévue).
- **Jour 5 :** Soutenance finale (15-20 min) devant l'équipe technique de Docodify.

*Livrable S4 : Dashboard enrichi (provisionné ou exporté en JSON), README à jour, support de présentation.*
