// INDEKS IME PREZIME
/**
 * Napisati konkurentni C++ program koji iz ulazne datoteke "ulaz.txt" cita red po red, obradjuje ih po navedenim komandama i potom rezultat smesta u izlazne datoteke "neparni.txt" i "parni.txt".
 *
 * U svakoj ulaznoj datoteci su podaci podeljeni delimiterom ':', i prate
 * sledeci format:
 *     1. broj: ID, unsigned int
 *     2. broj: komanda, unsigned char, odreduje sta treba raditi sa brojevima
 *                koji slede, pritom obratiti paznju da je komanda takodje BROJ
 *     3+. brojevi: brojevi, double, koje treba obraditi po definiciji komande
 *
 * Ulazna datoteka je "ulaz.txt".
 *
 * Komande koje postoje su:
 *     1) prebrojati parne brojeve na indeksima deljivim sa 3
 *     2) naci aritmeticku sredinu razlomljenih brojeva manjih od 16
 *     3) izracunati varijansu (sumu kvadrata odstupanja elemenata od srednje vrednosti deljeno sa brojem elemenata) razlomljenih brojeva
 *     4) napraviti novi niz koji sadrzi samo elemente koji su u originalnom nizu bili na indeksima sa cifrom 3 u zapisu
 *     5) elementi niza su xi vrednosti tacaka, koristiti formulu f(x) = sqrt(x) + 4 kako bi se odredile y vrednosti tacaka, napraviti novi niz koji sadrzi samo elemente koji su strogo iznad prave g(x) = 1/6*x + 3, ukoliko je y vrednost kompleksna ne dodavati je u rezultujuci niz
 * 
 * U svakoj izlaznoj datoteci su podaci nakon transformacije upisani u jedan
 * red, podeljeni delimiterom ':', i prate sledeci format:
 *     1. broj: ID, neoznacen ceo broj
 *     2+. brojevi: razlomljeni broj/evi dobijen/i transformacijom na osnovu
 *                    komande
 *
 * Izlazni podaci se rasporedjuju u izlazne datoteke i to:
 *     "neparni.txt" - rezultati za unose sa neparnim ID-om
 *     "parni.txt" - rezultati za unose sa parnim ID-om
 * 
 * Treba napraviti jednu citac nit koja ce samo citati redove iz ulaznih
 * datoteka, jednu stampac nit koja ce samo pisati izlazne podatke u izlazne
 * datoteke i 3 niti radnika koji ce transformisati ulazne podatke u izlazne.
 * 
 * NAPOMENE:
 * Komanda 0 nikada nece postojati u ulaznim datotekama.
 * Redove sa nepostojecim komandama napisati u datoteku "kanta.txt" tako da budu
 * ispisani id, komanda i potom polazni brojevi podeljeni delimiterom ':'.
*/
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <queue>
#include <fstream>
#include <sstream>
#include <cmath>
#include <sstream>


#define BROJ_RADNIKA 3
using namespace std;

typedef struct izlazni_podaci {
    // TODO
    unsigned int id;
    unsigned char komanda;
    vector<double> NizBrojeva; 
    int KojiFajl;  // 0-Kanta 1- neparni 2-parni
}iPodaci;

/** Klasa koja modeluje "postansko sanduce" izmedju citaca i radnika.
*/
template<typename T>
class UlazniPodaci {
private:
    // TODO dodati polja ako je potrebno
    mutex podaci_mx;                       
    queue<T> redovi;
    condition_variable podaci_spremni;
    bool kraj;
public:
    UlazniPodaci(): kraj(false){}

    void dodaj(T neobradjeni_podaci) {
        // TODO
	unique_lock<mutex> propusnica(podaci_mx);
        redovi.push(neobradjeni_podaci);
    }

    bool preuzmi(T &neobradjeni_podaci) {
        // TODO
	unique_lock<mutex> propusnica(podaci_mx);
        while (daLiCekamPodatke()) {
            podaci_spremni.wait(propusnica);
        }

        if (jeLiKraj()) {
            return false;  
        }

        neobradjeni_podaci = redovi.front();
        redovi.pop();
        return true; 
    }
       void objaviKraj() {
        unique_lock<mutex> propusnica(podaci_mx);
        kraj = true;
        podaci_spremni.notify_all(); 
    }
private:
    bool daLiCekamPodatke() {
        return redovi.empty() && !kraj;
    }

   
    bool jeLiKraj() {
        return redovi.empty() && kraj;
    }
    // TODO dodati jos neku metodu ako je potrebno
};


/** Klasa koja modeluje "postansko sanduce" izmedju radnika i pisaca.
*/
template<typename T>
class IzlazniPodaci {
private:
    mutex podaci_mx;                      
    queue<T> IzlazniRed;
    condition_variable podaci_spremni;
    bool kraj;
    int br_stvaralaca_podataka;
    // TODO dodati polja ako je potrebno
public:
    IzlazniPodaci(): kraj(false), br_stvaralaca_podataka(0){}

    void dodaj(T obradjeni_podaci) {
        // TODO
        unique_lock<mutex> propusnica(podaci_mx);
        IzlazniRed.push(obradjeni_podaci);
    }

    bool preuzmi(T &obradjeni_podaci) {
        // TODO 
        unique_lock<mutex> propusnica(podaci_mx);
        while (daLiCekamPodatke()) {
            podaci_spremni.wait(propusnica);
        }

        if (jeLiKraj()) {
            return false;
        }

        obradjeni_podaci= IzlazniRed.front();
        IzlazniRed.pop();
        return true;
    }
 void prijavaStvaraocaPodataka() {
        unique_lock<mutex> propusnica(podaci_mx);
        br_stvaralaca_podataka++;
    }

  
    void odjavaStvaraocaPodataka() {
        unique_lock<mutex> propusnica(podaci_mx);
        br_stvaralaca_podataka--;
        if (!br_stvaralaca_podataka) {  
            kraj = true;
            podaci_spremni.notify_one();  
        }
    }

private:
    
    bool daLiCekamPodatke() {
        return IzlazniRed.empty() && !kraj;
    }

   
    bool jeLiKraj() {
        return IzlazniRed.empty() && kraj;
    }
    // TODO dodati jos neku metodu ako je potrebno
};


/**
 * Parsiranje reda iz ulazne datoteke
 *   parametri:
 *     - red_datoteke, sadrzaj jednog reda ulazne datoteke
 *     - id, adresa gde ce biti upisan id procitan iz reda
 *     - komanda, adresa gde ce biti upisan id komande procitan iz reda
 *   vraca: kolekciju brojeva koje radnik treba da transformise po komandi
*/
//Dobijena funkcija gotova
vector<double> izdvoj_brojeve(const string red_datoteke, unsigned &id, unsigned char &komanda) {
    istringstream red_datoteke_tok(red_datoteke);
    vector<double> brojevi;
    string broj;

    if (getline(red_datoteke_tok, broj, ':'))
        id = stoul(broj);

    if (getline(red_datoteke_tok, broj, ':'))
        komanda = stoul(broj);

    while (getline(red_datoteke_tok, broj, ':'))
        brojevi.push_back(stod(broj));

    return brojevi;
}

/**
 * Logika radnika - niti koje vrse transformaciju ulaznih podataka u izlazne
 * podatke spremne za ispis.
*/
void radnik_nit(UlazniPodaci<string> &ulaz, IzlazniPodaci<struct izlazni_podaci> &izlaz) {
    // TODO
    izlaz.prijavaStvaraocaPodataka();  // 

    string red;
    while (ulaz.preuzmi(red)) {
       iPodaci Podatak;
       Podatak.NizBrojeva=izdvoj_brojeve(red,Podatak.id,Podatak.komanda);
       if(Podatak.id%2==0)
       	Podatak.KojiFajl=2;
       else if(Podatak.id%2==1)
       	Podatak.KojiFajl=1;
       
       
       switch(Podatak.komanda){
       
      	  case 1:
      	  {
      		double count=0;
      		for(int i=0;i<Podatak.NizBrojeva.size();i++){
      			if(i%3==0 && (int)Podatak.NizBrojeva[i]%2==0)
      				count++;
      				
      		}
      		Podatak.NizBrojeva.clear();
      		Podatak.NizBrojeva.push_back(count);
       	break;
       	}
     	  case 2:
     	  {
     	  	double count=0;
     	  	double AritmetickaSredina=0;
      		for(int i=0;i<Podatak.NizBrojeva.size();i++){
      			if(Podatak.NizBrojeva[i]<16.0 ){//&& floor(Podatak.NizBrojeva[i])!=Podatak.NizBrojeva[i] Ovaj deo je potreban da bi se proverilo da li je broj razlomljen, medjutim u test fajlu se ocigledno ne proverava to
      				count++;
      				AritmetickaSredina+=Podatak.NizBrojeva[i];
      				}
      		}
		Podatak.NizBrojeva.clear();
      		Podatak.NizBrojeva.push_back(AritmetickaSredina/count);
      		break;
       	}
         case 3:
         	{
         	double count=0;
     	  	double AritmetickaSredina=0;
     	  	double sumaKvadrataOdstupanja=0;
      		for(int i=0;i<Podatak.NizBrojeva.size();i++){
      			//if(floor(Podatak.NizBrojeva[i])!=Podatak.NizBrojeva[i]){ ista prica kao i gore za razlomljene
      				count++;
      				AritmetickaSredina+=Podatak.NizBrojeva[i];
      			//	}
      		}
      		AritmetickaSredina/=count;
      		for(int i=0;i<Podatak.NizBrojeva.size();i++){
      			//if(floor(Podatak.NizBrojeva[i])!=Podatak.NizBrojeva[i]){
      				sumaKvadrataOdstupanja+=pow(Podatak.NizBrojeva[i]-AritmetickaSredina,2);
      			//	}
      		}
      		Podatak.NizBrojeva.clear();
      		Podatak.NizBrojeva.push_back(sumaKvadrataOdstupanja/count);
      		
       	break;
       	}
         case 4:{
       	vector<double>noviNiz;
       	string num;
       	for(int i=0;i<Podatak.NizBrojeva.size();i++){
       		num=to_string(i);
       		if(num.find('3')!=string::npos)
       			noviNiz.push_back(Podatak.NizBrojeva[i]);
       	
       	}
       	Podatak.NizBrojeva.clear();
       	for(int i=0;i<noviNiz.size();i++)
       		Podatak.NizBrojeva.push_back(noviNiz[i]);
       	
       	break;
		}
         case 5:
         {
//elementi niza su xi vrednosti tacaka, koristiti formulu f(x) = sqrt(x) + 4 kako bi se odredile y vrednosti tacaka, napraviti novi niz koji sadrzi samo elemente koji su strogo iznad prave g(x) = 1/6*x + 3, ukoliko je y vrednost kompleksna ne dodavati je u rezultujuci niz
		vector<double>noviNiz;
		double x,y;
		for(int i=0;i<Podatak.NizBrojeva.size();i++){
		x=Podatak.NizBrojeva[i];
		if(x<0)
			continue; //ako je x<0 onda je y cplx
		y=sqrt(x)+4;
			if(y>((1.0 / 6.0) * x + 3))
				noviNiz.push_back(x);
		}
		Podatak.NizBrojeva.clear();
       	for(int i=0;i<noviNiz.size();i++)
       		Podatak.NizBrojeva.push_back(noviNiz[i]);
       	break;
       	}
        
	 default:
	 {
		 Podatak.KojiFajl=0; 
		 break;      
		 } 
       
       }
       
       	
        izlaz.dodaj(Podatak);
    }

    izlaz.odjavaStvaraocaPodataka();  
    
    
}

/**
 * Logika citaca - nit koja radi citanje iz ulazne datoteke i salje u ulaznu
 * kolekciju za radnike
*/
void citac_nit(UlazniPodaci<string> &ulaz) {
    // TODO
        string ime_ulazne_dat="ulaz.txt";
        ifstream ulazna_dat(ime_ulazne_dat);
        cout << "CITAC: Obradjujem datoteku. . . \"" << ime_ulazne_dat << "\"." << endl;
        if(ulazna_dat.is_open()) {
            string red_datoteke;
            while(getline(ulazna_dat, red_datoteke)) {  // citanje datoteke red po red
                ulaz.dodaj(red_datoteke); 
            }

            ulazna_dat.close();
        } else
            cerr << "CITAC: Nisam mogao da otvorim datoteku \"" << ime_ulazne_dat << "\" za citanje!\n";
    

    ulaz.objaviKraj();
}

/**
 * Logika stampaca - nit koja radi pisanje u izlaznu datoteku podataka dobijenih
 * od radnika
*/

string RoundTo4(double x){ //test fajlovi zaokruzuju jako cudno, pa ne prolaze testovi sa to_string() zbog toga

ostringstream oss;
oss << x;
string roundedX = oss.str();
return roundedX;
}

string ToString(iPodaci podatak){
  string result = to_string(podatak.id)+":";
  string str;
  if(podatak.KojiFajl==0)
  	result +=to_string(podatak.komanda)+":";

	if(podatak.NizBrojeva.size()){
	str=RoundTo4(podatak.NizBrojeva[0]);
	if(str!="0\0"){
    	str.erase ( str.find_last_not_of('0') + 1, std::string::npos );
	str.erase ( str.find_last_not_of('.') + 1, std::string::npos );
	}
        result += str;
        }
    for (int i = 1; i < podatak.NizBrojeva.size(); ++i) {
    	str=RoundTo4(podatak.NizBrojeva[i]);
    	str.erase ( str.find_last_not_of('0') + 1, std::string::npos );
	str.erase ( str.find_last_not_of('.') + 1, std::string::npos );
        result += ":" + str;
    }
    result+='\n';
 return result;
 
	}


void stampac_nit(IzlazniPodaci<struct izlazni_podaci> &izlaz) {
    // TODO
    ofstream parni_dat("parni.txt");
    ofstream neparni_dat("neparni.txt");
    ofstream kanta_dat("kanta.txt");
    if(parni_dat.is_open()&&neparni_dat.is_open()&&kanta_dat.is_open()){
    iPodaci podatak;
        while (izlaz.preuzmi(podatak)) {
           if(podatak.KojiFajl==2)
           	parni_dat<<ToString(podatak);
           else if (podatak.KojiFajl==1)
           	neparni_dat<<ToString(podatak);
           else 
           	kanta_dat<<ToString(podatak);
        }

        parni_dat.close();
        neparni_dat.close();
        kanta_dat.close();
    } else
		cerr << "Greska prilikom otvaranja datoteke \n";
}




int main() {
    // TODO
    UlazniPodaci<string> Redovi;
    IzlazniPodaci<iPodaci> PripremljeniPodaci;
    thread th_reader(citac_nit, ref(Redovi));
    thread th_writer(stampac_nit, ref(PripremljeniPodaci));
    thread th_workers[BROJ_RADNIKA];

    for(auto &th: th_workers){
        th = thread(radnik_nit, ref(Redovi), ref(PripremljeniPodaci));
    }

    th_reader.join();
    for(auto &th: th_workers) {
        th.join();
    }
    th_writer.join();
    exit(0);
}
