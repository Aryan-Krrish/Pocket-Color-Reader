# **Pocket Color Reader**
**Détecteur de couleur portable avec LDR et écran OLED**

[![ESP8266 D1 Mini](https://via.placeholder.com/800x400/0066cc/ffffff?text=ESP8266+D1+Mini+Color+Reader)](https://github.com/)

## 🎯 **À quoi ça sert**
Le **Pocket Color Reader** analyse la couleur d'un objet en éclairant avec une LED RGB et en mesurant la lumière réfléchie par un LDR.  
**Fonctionne parfaitement sur** : papier imprimé, pages de livres, carton coloré, tissus lisses.  
Affiche le nom de couleur (24+ noms) + valeurs RGB sur un écran OLED 128x64.

**Utilisations** :  
- Identifier les couleurs pour projets artistiques/design  
- Contrôler la fidélité des impressions  
- Catalogue de couleurs pour couture/peinture  
- Projet éducatif (physique/optique)

---

## 🛠️ **Matériel requis**
ESP8266 D1 Mini (LOLIN/WEMOS)

1 LED WS2812 (D4)

LDR + résistance 10kΩ (A0)

Écran OLED SSD1306 128x64 I2C (D2=SDA, D1=SCL)

Bouton poussoir (D3)

Alimentation 5V/USB
## 📚 **Bibliothèques Arduino à installer**
Adafruit NeoPixel (gestion LED WS2812)

Adafruit GFX Library (graphismes OLED)

Adafruit SSD1306 (écran OLED)



**Arduino IDE** → Outils → Gérer les bibliothèques → rechercher et installer

---

## 🚀 **Installation et utilisation**
1. **Téléchargez le code** : `PocketColorReader.ino`
2. **Connectez le matériel** selon le schéma
3. **Upload** sur ESP8266 D1 Mini
4. **Test** : posez un papier coloré sur le LDR → appuyez sur le bouton

**Sortie Serial** (115200 bauds) :  
`Red  Green  Blue  Hue  Chroma  Name`

---

## ⚠️ **Limitations connues**
- **Fonctionne sur surfaces mates** (papier, livres imprimés)  
- **Moins précis sur** : métaux brillants, surfaces transparentes, textures très rugueuses  
- **Éclairage ambiant** : utiliser dans pièce sombre pour meilleurs résultats

---

## 🔧 **Personnalisation**
SENS_PCT = 80 // Luminosité LED (40-150)
WHITE_WRAW_MIN // Seuils détection blanc
NEUTRAL_C8_MAX // Seuils tons neutres

---

## 🔌 **Drivers ESP8266/ESP32 (CH340/CP2102)**
**Site chinois officiel pour drivers USB** :  
🇨🇳 **[WCH.cn - Drivers CH340/CH341](http://www.wch.cn/downloads/CH341SER_EXE.html)** [web:6]  
**Téléchargez** : `CH341SER.EXE` (Windows) ou version Mac/Linux

**Autres puces courantes** :
CP210x → https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers

CH340 → Site WCH ci-dessus (le plus courant sur AliExpress)


