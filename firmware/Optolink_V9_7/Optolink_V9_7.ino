
#include <Arduino.h>
#include <time.h>
#include <math.h>
#include <esp_sntp.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <PubSubClient.h>

// =====================================
// CONFIGURATION WIFI
// =====================================
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* otaUser = "admin";
const char* otaPassword = "CHANGE_TO_STRONG_OTA_PASSWORD";

// =====================================
// CONFIGURATION OPTOLINK
// =====================================
#define RX_PIN 6
#define TX_PIN 7

HardwareSerial Optolink(1);
WebServer server(80);

WiFiClient mqttTransport;
PubSubClient mqtt(mqttTransport);
const char* mqttUser = "YOUR_MQTT_USER";
const char* mqttPassword = "YOUR_MQTT_PASSWORD";
const char* mqttBase = "optolink_kw2";
unsigned long mqttRetry = 0;
String journal = "";
String identification = "En attente";
struct Mesure { const char* nom; uint16_t adresse; uint8_t len; char type; unsigned long periode; String valeur; unsigned long date; bool valide; String etat; unsigned long tentative; bool essaye; };
Mesure mesures[] = {
 {"Identification",0x00F8,2,'I',300000},
 {"Bruleur (code brut)",0x551E,1,'R',10000},
 {"Circulateur M2 (code brut)",0x3906,1,'R',30000},
 {"Exterieure filtree",0x5525,2,'T',30000},
 {"Exterieure instantanee",0x0800,2,'T',30000},
 {"Chaudiere",0x0802,2,'T',30000},
 {"Consigne chaudiere",0x5502,2,'T',30000},
 {"Depart chauffage (adresse historique)",0x080C,2,'T',900000},
 {"Depart M2",0x3900,2,'T',30000},
 {"Demarrages bruleur",0x088A,4,'N',60000},
 {"Heures bruleur stade 1",0x08A7,4,'H',60000},
 {"Mode M2 (code brut)",0x3301,1,'R',300000},
 {"Parallele M2",0x3304,1,'S',300000},
 {"Pente M2",0x3305,1,'P',300000},
 {"Ambiance normale M2",0x3306,1,'C',300000},
 {"Ambiance reduite M2",0x3307,1,'C',300000},
 {"Defaut general (code brut)",0x0847,1,'R',60000},
 {"Defaut bruleur (code brut)",0x0883,1,'R',60000},
 {"Salon",0x0898,2,'T',30000},
 {"Horaires M2 Lundi",0x3000,8,'W',300000},
 {"Horaires M2 Mardi",0x3008,8,'W',300000},
 {"Horaires M2 Mercredi",0x3010,8,'W',300000},
 {"Horaires M2 Jeudi",0x3018,8,'W',300000},
 {"Horaires M2 Vendredi",0x3020,8,'W',300000},
 {"Horaires M2 Samedi",0x3028,8,'W',300000},
 {"Horaires M2 Dimanche",0x3030,8,'W',300000},
 {"Identification et version (brut)",0x00F8,4,'X',300000},
 {"Horloge interne",0x088E,8,'D',120000},
 {"Codage A0 - Vitotrol",0x37A0,1,'K',300000},
 {"Codage B0 - Influence ambiante",0x37B0,1,'K',300000},
 {"Codage B2 - Facteur influence",0x37B2,1,'K',300000},
 {"Codage B5 - Economie circulateur",0x37B5,1,'K',300000},
 {"Codage B6 - Correction rapide",0x37B6,1,'K',300000},
 {"Codage B7 - Anticipation demarrage",0x37B7,1,'K',300000},
 {"Codage B8 - Gradient rechauffement",0x37B8,1,'K',300000},
 {"Codage B9 - Apprentissage demarrage",0x37B9,1,'K',300000},
 {"Codage C0 - Anticipation arret",0x37C0,1,'K',300000},
 {"Codage C1 - Temps abaissement",0x37C1,1,'K',300000},
 {"Codage C2 - Apprentissage arret",0x37C2,1,'K',300000},
 {"Codage C5 - Depart minimum",0x37C5,1,'K',300000},
 {"Codage C6 - Depart maximum",0x37C6,1,'K',300000},
 {"Codage E2 - Correction Vitotrol",0x37E2,1,'K',300000},
 {"Codage F8 - Seuil debut releve",0x37F8,1,'K',300000},
 {"Codage F9 - Seuil fin releve",0x37F9,1,'K',300000},
 {"Codage FA - Majoration rechauffage",0x37FA,1,'K',300000},
 {"Codage FB - Duree majoration",0x37FB,1,'K',300000},
 {"Debit fioul parametre (a verifier)",0x5726,2,'F',300000},
 {"Compteur fioul interne (a verifier)",0x7574,4,'L',60000},
 {"Bloc regulation M2 (experimental)",0x3500,22,'X',30000},
 {"Etat sonde ambiance M2",0x089D,1,'R',300000},
 {"Etat sonde 2 M2",0x3904,1,'R',300000},
 {"Etat sonde 17 M2",0x3905,1,'R',300000},
 {"Type regulation M2",0x3521,1,'R',300000},
 {"Mode economie M2",0x3302,1,'R',300000},
 {"Mode reception M2",0x3303,1,'R',300000},
 {"Sortie bruleur",0x0842,1,'R',300000},
 {"Sortie 52 fermeture (a verifier)",0x084C,1,'R',300000},
 {"Sortie 52 ouverture (a verifier)",0x084D,1,'R',300000},
 {"Consigne ambiance effective",0x3500,0,'V',60000},
 {"Consigne depart M2 candidate",0x3500,0,'V',60000},
 {"Regime effectif deduit",0x3500,0,'Z',60000},
 {"Anticipation estimee",0x3500,0,'Z',60000},
};
const size_t NB = sizeof(mesures)/sizeof(mesures[0]);
unsigned long indisponibles = 0, dernierSync = 0;
bool identOK = false;


unsigned long octets = 0;
unsigned long synchros = 0;
unsigned long succes = 0;
unsigned long erreurs = 0;
unsigned long mesuresRejetees = 0;

bool lectureActive = false;
bool otaActive = false;
bool otaOK = false;

uint8_t commande = 0;
uint8_t reponse[22];
uint8_t recu = 0;

unsigned long debutLecture = 0;
unsigned long derniereLecture = 0;

// =====================================
// JOURNAL
// =====================================
void logMessage(String message) {
  journal += String(millis() / 1000);
  journal += " s : " + message + "\n";

  while (journal.length() > 4000) {
    journal.remove(0, journal.indexOf('\n') + 1);
  }
}

String hexOctet(uint8_t valeur) {
  char texte[4];
  snprintf(texte, sizeof(texte), "%02X", valeur);
  return String(texte);
}

// MQTT: aucune souscription, aucune commande vers la chaudiere.
const char* mqttIds[] = {"", "bruleur_brut", "circulateur_m2_brut", "exterieure_filtree", "exterieure", "chaudiere", "consigne_chaudiere", "", "depart_m2", "demarrages", "heures_bruleur", "mode_m2_brut", "parallele_m2", "pente_m2", "confort_m2", "reduit_m2", "defaut_general_brut", "defaut_bruleur_brut", "salon", "horaires_lundi", "horaires_mardi", "horaires_mercredi", "horaires_jeudi", "horaires_vendredi", "horaires_samedi", "horaires_dimanche", "", "", "codage_a0", "codage_b0", "codage_b2", "codage_b5", "codage_b6", "codage_b7", "codage_b8", "codage_b9", "codage_c0", "codage_c1", "codage_c2", "codage_c5", "codage_c6", "codage_e2", "codage_f8", "codage_f9", "codage_fa", "codage_fb", "debit_fioul", "compteur_fioul", "", "", "", "", "", "", "", "", "", "", "ambiance_effective", "consigne_depart_m2_candidate", "regime_effectif", "anticipation_estimee"};
const size_t mqttNB=sizeof(mqttIds)/sizeof(mqttIds[0]);
static_assert(mqttNB==NB, "MQTT mapping mismatch");
bool mqttDirty[NB]={};
size_t discoveryIndex=0;
size_t clockDiscovery=0;
unsigned long clockLast=0;
volatile unsigned long ntpLast=0;
volatile bool ntpReady=false;
bool clockValid=false;
int64_t clockCivil=0;
unsigned long clockMillis=0;
String clockText;
const char* clockIds[]={"horloge","decalage_horloge","etat_horloge"};
void ntpSync(struct timeval*) { ntpReady=true; ntpLast=millis(); }
int bcd(uint8_t b) { return (b>>4)>9 || (b&15)>9 ? -1 : (b>>4)*10+(b&15); }
bool decodeClock(const uint8_t* b) {
  int a[8]; for(int i=0;i<8;i++) { a[i]=bcd(b[i]); if(a[i]<0) return false; }
  int y=a[0]*100+a[1];
  if(y<2000||y>2099||a[2]<1||a[2]>12||a[3]<1||a[3]>31||a[4]<1||a[4]>7||a[5]>23||a[6]>59||a[7]>59) return false;
  struct tm t={}; t.tm_year=y-1900; t.tm_mon=a[2]-1; t.tm_mday=a[3]; t.tm_hour=a[5]; t.tm_min=a[6]; t.tm_sec=a[7]; t.tm_isdst=-1;
  time_t epoch=mktime(&t);
  if(epoch<0||t.tm_mday!=a[3]||t.tm_mon!=a[2]-1||t.tm_hour!=a[5]) return false;
  clockCivil=epoch; clockMillis=millis(); clockValid=true;
  char buf[32]; snprintf(buf,sizeof(buf),"%04d-%02d-%02d %02d:%02d:%02d",y,a[2],a[3],a[5],a[6],a[7]); clockText=buf;
  return true;
}
bool clockFresh() { return clockValid && millis()-clockMillis<360000; }
bool offsetReady() { return clockFresh() && ntpReady && millis()-ntpLast<86400000UL; }
double clockOffset() { return (clockCivil + (millis()-clockMillis)/1000.0 - (double)time(nullptr))/60.0; }

unsigned long diagLast=0;
size_t diagIndex=0;
const char* diagIds[]={"lectures_ok","erreurs","indisponibles","synchros","mesures_rejetees"};
String mqttTopic(size_t i) { return String(mqttBase)+"/"+mqttIds[i]; }
void gererMQTT() {
  if(WiFi.status()!=WL_CONNECTED) return;
  if(!mqtt.connected()) {
    if(mqttRetry && millis()-mqttRetry<30000) return;
    mqttRetry=millis();
    if(!mqtt.connect(mqttBase,mqttUser,mqttPassword,"optolink_kw2/status",0,true,"offline")) return;
    mqtt.publish("optolink_kw2/status","online",true);
    discoveryIndex=1; diagIndex=0; clockDiscovery=0; clockLast=0;
    for(size_t i=1;i<mqttNB;i++) mqttDirty[i]=true;
  }
  mqtt.loop();
  if(discoveryIndex<mqttNB) {
    size_t i=discoveryIndex;
    if(!mqttIds[i][0]) { discoveryIndex++; return; }
    Mesure &m=mesures[i];
    String t=mqttTopic(i);
    const char* nom=m.nom;
    // Conserver les noms Discovery historiques pour les identifiants HA.
    if(i==18) nom="Salon (experimental)";
    if(i==8) nom="Depart M2 (a verifier)";
    if(i==12) nom="Parallele M2 (a verifier)";
    if(i==13) nom="Pente M2 (a verifier)";
    String p=String("{\"name\":\"")+nom+"\",\"unique_id\":\"optolink_kw2_"+mqttIds[i]+"\",\"state_topic\":\""+t+"/state\",\"availability_topic\":\"optolink_kw2/status\",\"expire_after\":"+String(m.periode/1000*4+60);
    if(m.type=='T'||m.type=='C'||m.type=='V') p+=",\"device_class\":\"temperature\",\"unit_of_measurement\":\"°C\",\"state_class\":\"measurement\"";
    if(m.type=='S') p+=",\"unit_of_measurement\":\"K\"";
    if(m.type=='H') p+=",\"unit_of_measurement\":\"h\",\"state_class\":\"total_increasing\"";
    if(m.type=='F') p+=",\"unit_of_measurement\":\"L/h\"";
    if(m.type=='L') p+=",\"unit_of_measurement\":\"L\",\"device_class\":\"volume\",\"state_class\":\"total_increasing\"";
    if(m.adresse==0x37B8) p+=",\"state_class\":\"measurement\"";
    if(m.type=='K') p+=",\"entity_category\":\"diagnostic\"";
    if(m.type=='N') p+=",\"state_class\":\"total_increasing\"";
    p+=",\"device\":{\"identifiers\":[\"optolink_kw2\"],\"name\":\"Vitotronic KW2\",\"manufacturer\":\"Viessmann\",\"model\":\"Vitotronic 200 KW2\"}}";
    String config=String("homeassistant/sensor/optolink_kw2/")+mqttIds[i]+"/config";
    if(mqtt.publish(config.c_str(),p.c_str(),true)) discoveryIndex++;
    return;
  }
  if(diagIndex<5) {
    String id=diagIds[diagIndex];
    String cfg=String("{\"name\":\"Optolink ")+id+"\",\"unique_id\":\"optolink_kw2_"+id+"\",\"state_topic\":\"optolink_kw2/diag/"+id+"\",\"availability_topic\":\"optolink_kw2/status\",\"entity_category\":\"diagnostic\",\"expire_after\":180,\"device\":{\"identifiers\":[\"optolink_kw2\"]}}";
    if(mqtt.publish((String("homeassistant/sensor/optolink_kw2/")+id+"/config").c_str(),cfg.c_str(),true)) diagIndex++;
    return;
  }
  if(clockDiscovery<3) {
    size_t i=clockDiscovery; String id=clockIds[i];
    const char* names[]={"Horloge interne","Decalage horloge","Etat horloge"};
    String cfg=String("{\"name\":\"")+names[i]+"\",\"unique_id\":\"optolink_kw2_"+id+"\",\"state_topic\":\"optolink_kw2/clock/"+id+"\",\"availability_topic\":\"optolink_kw2/status\",\"expire_after\":180,\"entity_category\":\"diagnostic\"";
    if(i==1) cfg+=",\"unit_of_measurement\":\"min\",\"state_class\":\"measurement\"";
    cfg+=",\"device\":{\"identifiers\":[\"optolink_kw2\"]}}";
    if(mqtt.publish((String("homeassistant/sensor/optolink_kw2/")+id+"/config").c_str(),cfg.c_str(),true)) clockDiscovery++;
    return;
  }
  if(!clockLast || millis()-clockLast>=30000) {
    bool ready=offsetReady(); double d=ready?clockOffset():0;
    String vals[]={clockFresh()?clockText:String("unknown"),ready?String(d,2):String("unknown"),ready?(fabs(d)>2?String("Decalage"):String("Normal")):String("Indisponible")};
    bool ok=true; for(size_t i=0;i<3;i++) if(!mqtt.publish((String("optolink_kw2/clock/")+clockIds[i]).c_str(),vals[i].c_str(),false)) ok=false;
    if(ok) clockLast=millis();
  }
  if(!diagLast || millis()-diagLast>=60000) {
    unsigned long values[]={succes,erreurs,indisponibles,synchros,mesuresRejetees};
    bool ok=true;
    for(size_t j=0;j<5;j++) if(!mqtt.publish((String("optolink_kw2/diag/")+diagIds[j]).c_str(),String(values[j]).c_str(),false)) ok=false;
    if(ok) diagLast=millis();
  }
  for(size_t i=1;i<mqttNB;i++) {
    if(!mqttIds[i][0]||!mqttDirty[i]) continue;
    Mesure &m=mesures[i];
    if(!m.valide || m.etat!="OK" || millis()-m.date>m.periode*4+60000) { mqttDirty[i]=false; continue; }
    String v=m.valeur;
    if(m.type=='Z') { /* conserver le texte entier */ } else if(m.type=='W') {
      int sep=v.indexOf(" | ");
      if(sep>=0) v=v.substring(sep+3);
    } else {
      int space=v.indexOf(' '); if(space>=0) v.remove(space);
    }
    if(mqtt.publish((mqttTopic(i)+"/state").c_str(),v.c_str(),false)) mqttDirty[i]=false;
    break;
  }
}

// =====================================
// PAGE HTML
// =====================================
void pageAccueil() {
  String html = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta http-equiv="refresh" content="2">
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body {font-family:Arial;background:#eef2f5;padding:20px}
.card {background:white;padding:18px;margin-bottom:15px;border-radius:10px}
h1 {color:#23476b}
.good {color:green}
.bad {color:red}
pre {background:#17212b;color:#9affaa;padding:15px;overflow:auto}
</style>
</head>
<body>
<h1>Optolink Vitotronic V9.7</h1>
<div class="card">
<h2>Connexion</h2>
)HTML";

  html += "<p>IP : " + WiFi.localIP().toString() + "</p>";
  html += "<p>WiFi : " + String(WiFi.RSSI()) + " dBm</p>";
  html += "<p>RX : GPIO6 / TX : GPIO7</p>";
  html += String("<p>MQTT : ") + (mqtt.connected()?"Connecte":"Deconnecte") + "</p>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>Chaudiere</h2>";
  html += "<p>Identification : " + identification + "</p>";
  html += "<p>Lecture seule - MQTT Discovery</p><table style='width:100%;text-align:left'><tr><th>Parametre</th><th>Adresse</th><th>Valeur</th><th>Age</th><th>Etat</th></tr>";
  for (size_t i=1;i<NB;i++) {
    Mesure &m=mesures[i];
    html += "<tr><td>" + String(m.nom) + "</td><td>" + hexOctet(m.adresse>>8)+hexOctet(m.adresse&255) + "</td><td>";
    html += m.valide ? m.valeur : String("---");
    if(i==1 || i==2) { if(m.valide && m.etat=="OK") html += m.valeur=="0x00" ? " (Arret)" : m.valeur=="0x01" ? " (Marche)" : " (Code inconnu)"; }
    if((i==16 || i==17) && m.valide && m.etat=="OK" && m.valeur=="0x00") html += " (Aucun defaut signale)";
    html += "</td><td>";
    html += m.valide ? String((millis()-m.date)/1000)+" s" : String("---");
    html += "</td><td>" + m.etat + "</td></tr>";
  }
  html += "</table>";

  if (synchros > 0 && millis()-dernierSync < 10000) {
    html += "<p class='good'>Synchronisation recue</p>";
  } else {
    html += "<p class='bad'>Aucune synchronisation</p>";
  }

  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>Diagnostic Optolink</h2>";
  html += String("<p>Horloge NTP : ")+(ntpReady?"Synchronisee":"En attente")+"</p>";
  html += String("<p>Decalage horloge chaudiere : ")+(offsetReady()?String(clockOffset(),2)+" min":String("Indisponible"))+"</p>";

  html += "<p>Octets recus : " + String(octets) + "</p>";
  html += "<p>Synchronisations 05 : " + String(synchros) + "</p>";
  html += "<p>Lectures OK : " + String(succes) + "</p>";
  html += "<p>Erreurs : " + String(erreurs) + "</p><p>Valeurs indisponibles : " + String(indisponibles) + "</p>";
  html += "<p>Mesures de temperature rejetees : " + String(mesuresRejetees) + "</p>";
  html += "</div>";

  html += "<div class='card'>";
  html += "<h2>Journal communication</h2>";
  html += "<pre>" + journal + "</pre>";
  html += "</div>";

  html += "<p><a href='/reset'>Effacer le journal</a></p>";
  html += "<p><a href='/update'>Mise a jour firmware OTA</a></p>";
  html += "</body></html>";

  server.send(200, "text/html", html);
}

// =====================================
// ENVOI COMMANDE KW - LECTURE SEULE
// =====================================
void envoyerLecture() {

  uint16_t adresse = mesures[commande].adresse;

  uint8_t trame[] = {
    0x01,
    0xF7,
    (uint8_t)(adresse >> 8),
    (uint8_t)(adresse & 0xFF),
    mesures[commande].len
  };

  mesures[commande].tentative=millis();
  mesures[commande].essaye=true;
  recu = 0;
  lectureActive = true;
  debutLecture = millis();
  derniereLecture = millis();

  Optolink.write(trame, sizeof(trame));
  Optolink.flush();

  String texte = "TX : ";

  for (int i = 0; i < 5; i++) {
    texte += hexOctet(trame[i]) + " ";
  }

  logMessage(texte);
}

// =====================================
// TRAITEMENT REPONSE
// =====================================
void avancer() {} // selection au prochain signal de synchronisation
bool choisirMesure() {
  if(!identOK) { commande=0; return true; }
  unsigned long now=millis();
  // Priorite aux mesures jamais essayees, puis au retard relatif.
  int best=-1; float score=-1;
  for(size_t i=1;i<NB;i++) {
    Mesure &m=mesures[i];
    if(m.len==0) continue; // donnees derivees, jamais interrogees
    float p=m.essaye ? float(now-m.tentative)/m.periode : 2.0f;
    if(p>=1 && p>score) { best=i; score=p; }
  }
  if(best<0) return false;
  commande=best; return true;
}

// Les quatre dernieres mesures sont derivees du meme bloc, sans requete KW.
void derive(size_t i, bool valid, String value) {
  Mesure &m=mesures[i];
  if(valid) { m.valeur=value; m.date=millis(); m.valide=true; m.etat="OK"; mqttDirty[i]=true; }
  else { m.etat="Indisponible (derniere valeur conservee)"; mqttDirty[i]=false; }
}
bool freshMeasure(size_t i) {
  Mesure &m=mesures[i]; return m.valide && m.etat=="OK" && millis()-m.date<=m.periode*2+60000;
}
void decodeM2(const uint8_t* b) {
  int16_t room=int16_t(uint16_t(b[12]) | (uint16_t(b[13])<<8));
  int16_t flow=int16_t(uint16_t(b[17]) | (uint16_t(b[18])<<8));
  bool roomOK=room>=0 && room<=400;
  derive(NB-4,roomOK,String(room/10.0,1)+" &deg;C");
  derive(NB-3,flow>=0 && flow<=1000,String(flow/10.0,1)+" &deg;C");
  bool targets=freshMeasure(14)&&freshMeasure(15);
  int normal=mesures[14].valeur.toInt()*10, reduced=mesures[15].valeur.toInt()*10;
  bool comfort=roomOK&&targets&&normal!=reduced&&room==normal;
  bool eco=roomOK&&targets&&normal!=reduced&&room==reduced;
  derive(NB-2,roomOK&&targets,comfort?String("Confort"):eco?String("Reduit"):String("Autre"));
  bool known=false, scheduled=false; int next=1441;
  if(clockFresh() && targets && normal!=reduced && roomOK && freshMeasure(11) && mesures[11].valeur=="0x03") {
    time_t epoch=clockCivil+(millis()-clockMillis)/1000; struct tm t={}; localtime_r(&epoch,&t);
    size_t day=19+(t.tm_wday+6)%7; int minute=t.tm_hour*60+t.tm_min;
    if(freshMeasure(day)) {
      known=true; String raw=mesures[day].valeur;
      for(int j=0;j<4;j++) {
        int p=j*6; if(raw.length()<p+5) {known=false;break;}
        int x=strtol(raw.substring(p,p+2).c_str(),nullptr,16), y=strtol(raw.substring(p+3,p+5).c_str(),nullptr,16);
        if(x==255&&y==255) continue;
        if(x==255||y==255||(x>>3)>23||(y>>3)>24||(x&7)>5||(y&7)>5||((y>>3)==24&&(y&7))) {known=false;break;}
        int start=(x>>3)*60+(x&7)*10, end=(y>>3)*60+(y&7)*10;
        if(end<=start) {known=false;break;}
        if(minute>=start&&minute<end) scheduled=true;
        if(start>minute && start-minute<next) next=start-minute;
      }
    }
  }
  // Ne pas confondre une derogation manuelle avec une anticipation certaine.
  bool flags=freshMeasure(33) && mesures[33].valeur.toInt()==1;
  bool estimate=known&&flags&&comfort&&!scheduled&&next<=150;
  derive(NB-1,known&&flags&&(comfort||eco),estimate?String("Probable"):String("Non detectee"));
}

void traiterReponse() {
  lectureActive = false;
  Mesure &m = mesures[commande];
  uint32_t brut=0; bool tousFF=true;
  for (uint8_t i=0;i<m.len;i++) { if(i<4) brut |= uint32_t(reponse[i]) << (8*i); if(reponse[i]!=255) tousFF=false; }
  String v; bool ok=true;
  if(m.type=='I') {
    identification=hexOctet(reponse[0])+hexOctet(reponse[1]);
    identOK=(identification=="2098");
    if(identOK) identification += " - Vitotronic 200 KW2";
    else { erreurs++; m.etat="ID inattendu"; avancer(); return; }
    v=identification;
  } else if(m.type=='D') {
    if(tousFF || !decodeClock(reponse)) { ok=false; clockValid=false; }
    else { v=clockText+" | "; for(uint8_t i=0;i<m.len;i++) { if(i) v+=" "; v+=hexOctet(reponse[i]); } clockLast=0; }
  } else if((m.type=='X'||m.type=='W')) {
    for(uint8_t i=0;i<m.len;i++) { if(i) v+=" "; v+=hexOctet(reponse[i]); }
    if(m.adresse==0x3500 && m.len==22) {
      decodeM2(reponse);
      if(tousFF) ok=false;
      int16_t candidate=int16_t(uint16_t(reponse[12]) | (uint16_t(reponse[13])<<8));
      if(candidate>=0 && candidate<=400) v+=" | Consigne ambiance candidate: "+String(candidate/10.0,1)+" C";
    }
    if(m.type=='W' && m.len==8) {
      v+=" | ";
      for(uint8_t i=0;i<8;i+=2) {
        if(i) v+=" ; ";
        for(uint8_t j=i;j<i+2;j++) {
          if(j!=i) v+="-";
          uint8_t x=reponse[j];
          if(x==255) v+="--";
          else if((x>>3)>24 || (x&7)>5 || ((x>>3)==24 && (x&7)!=0)) v+="?";
          else { char hhmm[8]; snprintf(hhmm,sizeof(hhmm),"%02u:%02u",unsigned(x>>3),unsigned((x&7)*10)); v+=hhmm; }
        }
      }
    }
   } else if(m.type=='K') {
    int x=reponse[0], lo=0, hi=254;
    switch(m.adresse) {
      case 0x37A0: case 0x37B7: case 0x37C0: hi=2; break;
      case 0x37B0: hi=3; break;
      case 0x37B2: hi=31; break;
      case 0x37B5: hi=8; break;
      case 0x37B6: case 0x37B9: case 0x37C2: hi=1; break;
      case 0x37B8: lo=10; hi=255; break;
      case 0x37C1: hi=12; break;
      case 0x37C5: case 0x37C6: lo=1; hi=127; break;
      case 0x37E2: hi=99; break;
      case 0x37F8: x=int8_t(reponse[0]); lo=-61; hi=10; break;
      case 0x37F9: x=int8_t(reponse[0]); lo=-60; hi=10; break;
      case 0x37FA: hi=50; break;
      case 0x37FB: hi=150; break;
    }
    if(x<lo || x>hi) ok=false;
    else v=String(x)+" (0x"+hexOctet(reponse[0])+")";
  } else if(tousFF && m.type!='T' && m.type!='S') ok=false;
  else if(m.type=='F') { if(brut>9999) ok=false; else v=String(brut/10.0,1)+" L/h"; }
  else if(m.type=='L') { if(brut>4294672296UL) ok=false; else v=String(brut/1000.0,3)+" L"; }
  else if(m.type=='T') {
    float t=int16_t(brut)/10.0f;
    float mini=0, maxi=110;
    switch(m.adresse) {
      case 0x0898: maxi=40; break;
      case 0x5525: case 0x0800: mini=-40; maxi=60; break;
      case 0x080C: case 0x3900: case 0x3902: maxi=100; break;
      default: break;
    }
    if((tousFF && m.adresse!=0x5525 && m.adresse!=0x0800) || brut==0x7FFF || t<mini || t>maxi) {
      mesuresRejetees++;
      m.etat="Temperature rejetee (derniere valeur conservee)";
      mqttDirty[commande]=false;
      logMessage(String("Temperature rejetee ")+m.nom+" : "+String(t,1)+" C");
      avancer(); return;
    }
    else v=String(t,1)+" &deg;C";
  } else if(m.type=='C') {
    if(brut>100) ok=false; else v=String(brut)+" &deg;C";
  } else if(m.type=='S') v=String(int8_t(brut))+" K";
  else if(m.type=='P') v=String(brut/10.0,1);
  else if(m.type=='H') v=String(brut/3600.0,4)+" h";
  else if(m.type=='N') v=String(brut);
  else v="0x"+hexOctet(reponse[0]);
  if(ok) { m.valeur=v; m.date=millis(); m.valide=true; m.etat="OK"; mqttDirty[commande]=true; succes++; }
  else { m.etat="Indisponible (derniere valeur conservee)"; indisponibles++; }
  avancer();
}

// =====================================
// RECEPTION OPTOLINK
// =====================================
void gererOptolink() {

  while (Optolink.available()) {

    uint8_t c = Optolink.read();
    octets++;

    logMessage("RX : " + hexOctet(c));

    if (lectureActive) {

      if(recu < sizeof(reponse)) reponse[recu++] = c;

      if (recu >= mesures[commande].len) {
        traiterReponse();
      }

    } else if (c == 0x05) {

      synchros++;
      dernierSync=millis();

      if ((!mesures[0].essaye || millis() - derniereLecture >= 2000) && choisirMesure()) {
        envoyerLecture();
      }
    }
  }

  if (lectureActive &&
      millis() - debutLecture > 2000) {

    lectureActive = false;
    recu = 0;
    erreurs++;
    mesures[commande].etat="Timeout";
    avancer();
    logMessage("ERREUR : absence de reponse");
  }
}

// =====================================
// CONFIGURATION OTA WEB
// =====================================
void configurerOTA() {

  server.on("/update", HTTP_GET, []() {

    if (!server.authenticate(otaUser, otaPassword)) {
      server.requestAuthentication();
      return;
    }

    server.send(200, "text/html",
      "<h1>Mise a jour Optolink</h1>"
      "<form method='POST' action='/update' "
      "enctype='multipart/form-data'>"
      "<input type='file' name='firmware' accept='.bin'>"
      "<input type='submit' value='Televerser'>"
      "</form>");
  });

  server.on("/update", HTTP_POST, []() {

    if (!server.authenticate(otaUser, otaPassword)) {
      server.requestAuthentication();
      return;
    }

    server.send(
      otaOK ? 200 : 500,
      "text/plain",
      otaOK ? "Mise a jour OK - Redemarrage"
            : "Erreur OTA"
    );

    if (otaOK) {
      delay(1000);
      ESP.restart();
    }

    otaActive = false;

  }, []() {

    if (!server.authenticate(otaUser, otaPassword)) {
      return;
    }

    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {

      otaActive = true;
      otaOK = false;
      lectureActive = false;

      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        logMessage("Erreur demarrage OTA");
      }

    } else if (upload.status == UPLOAD_FILE_WRITE) {

      if (Update.isRunning()) {
        Update.write(upload.buf, upload.currentSize);
      }

    } else if (upload.status == UPLOAD_FILE_END) {

      otaOK = Update.isRunning() &&
              !Update.hasError() &&
              Update.end(true);

    } else if (upload.status == UPLOAD_FILE_ABORTED) {

      Update.abort();
      otaActive = false;
      otaOK = false;
    }
  });
}

// =====================================
// SETUP
// =====================================
void setup() {

  pinMode(TX_PIN, OUTPUT);
  digitalWrite(TX_PIN, HIGH);

  Optolink.begin(
    4800,
    SERIAL_8E2,
    RX_PIN,
    TX_PIN,
    false
);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname("optolink");
  WiFi.begin(ssid, password);
  WiFi.setAutoReconnect(true);
  sntp_set_time_sync_notification_cb(ntpSync);
  configTzTime("CET-1CEST,M3.5.0/2,M10.5.0/3", "pool.ntp.org", "time.cloudflare.com");

  for(size_t i=0;i<NB;i++) mesures[i].etat="En attente";
  server.on("/", pageAccueil);

  server.on("/reset", []() {
    journal = "";
    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
  });

  configurerOTA();
  server.begin();
  mqtt.setServer("YOUR_MQTT_BROKER_HOST",1883);
  mqtt.setBufferSize(1024);
  mqtt.setSocketTimeout(1);
  mqttTransport.setConnectionTimeout(1000);

  logMessage("Optolink V9.7 demarre");
  logMessage("UART 4800 8E2");
  logMessage("Attente synchronisation 05");
}

// =====================================
// LOOP
// =====================================
void loop() {

  if (!otaActive) {
    gererOptolink();
  }

  server.handleClient();
  if(!otaActive && !lectureActive) gererMQTT();

  delay(1);
}
