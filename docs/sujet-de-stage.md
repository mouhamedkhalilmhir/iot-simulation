# Sujet de Stage : Simulation et Supervision d'un Environnement IIoT

## Contexte de l'Entreprise
**Docodify Technologies** est une entreprise innovante spécialisée dans l'Industrial Internet of Things (IIoT). Nous concevons des solutions pour numériser, superviser et optimiser les lignes de production de nos clients industriels. Dans le cadre de son développement, l'équipe R&D souhaite mettre à disposition un environnement de simulation de bout-en-bout permettant de tester nos intégrations logicielles.

## Contexte Technique
L'architecture cible reproduit une usine fictive équipée de 3 lignes de production. Pour des raisons de cybersécurité, le réseau industriel (OT) et le réseau informatique (IT) sont strictement séparés. 
- **La zone OT** contient un automate simulé (Node-RED) générant des données de production.
- **La zone IT** contient la base de données (InfluxDB) et l'outil de visualisation (Grafana).
- **La frontière** est assurée par un broker de messages (Mosquitto) et un agent de collecte (Telegraf).

## Objectifs du Stage
Durant ces 4 semaines, vous prendrez en main cette architecture simulée. L'objectif principal est de comprendre le cycle de vie de la donnée industrielle : de sa génération sur la ligne de production jusqu'à sa visualisation dans un tableau de bord, en passant par sa transmission sécurisée.

## Compétences Visées
- **Techniques :** 
  - Déploiement via Docker et Docker Compose.
  - Compréhension du protocole MQTT.
  - Manipulation de Node-RED (programmation visuelle).
  - Utilisation de bases de données temporelles (InfluxDB).
  - Création de tableaux de bord (Grafana).
  - Utilisation de base de Git.
- **Transversales :** Autonomie, rigueur, documentation technique et présentation orale.

## Prérequis
- Bases de la programmation (algorithmique, scripts simples).
- Notions de réseau informatique (IP, ports).
- *Aucune expérience préalable en IIoT n'est requise.*

## Livrables Attendus
À l'issue du stage, vous devrez fournir :
1. Un environnement fonctionnel et modifié (Flow Node-RED mis à jour, Dashboard Grafana enrichi).
2. Un fichier `README.md` documentant vos ajouts.
3. Le code déposé sur votre **propre repository GitHub** (obtenu en forkant le dépôt officiel Docodify).
4. Une présentation finale (soutenance de 15 à 20 minutes) avec démonstration de votre environnement.

## Modalités d'Encadrement
Vous serez accompagné(e) par un ingénieur IIoT tuteur. Un point d'étape hebdomadaire (30 minutes) sera planifié chaque fin de semaine pour valider les acquis et lever les points de blocage éventuels.
