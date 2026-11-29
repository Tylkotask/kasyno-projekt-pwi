#include <iostream>
#include <fstream>
#include <string>
#include <random>
#include <stdexcept>

using namespace std;

using Pieniadze=unsigned long long;
const Pieniadze LIMIT=1000000000000ULL;
const Pieniadze MIN_STAWKA=10;
const Pieniadze BILANS_PO_RESECIE=1000;
const string PLIK="bilans.txt";

Pieniadze dodaj(Pieniadze a, Pieniadze b){
    if(a>LIMIT-b){
        throw overflow_error("Przekroczono limit pieniędzy.");
    }
    return a+b;
}

Pieniadze odejmij(Pieniadze a, Pieniadze b){
    if(b>a){
        throw runtime_error("Nie masz wystarczających środków.");
    }
    return a-b;
}
Pieniadze tekstNaLiczbe(const string& tekst){
    if(tekst.empty()){
        throw runtime_error("Nie wpisano liczby.");
    }
    for(char znak:tekst){
        if(znak<'0' or znak>'9'){
            throw runtime_error("Wpisz samą liczbę, bez kropek i spacji.");
        }
    }
    try{
        return stoull(tekst);
    }
    catch (const out_of_range&){
        throw runtime_error("Wpisana liczba jest zbyt duża.");
    }
    catch (const invalid_argument&){
        throw runtime_error("Podany tekst nie jest interpretowalny jako liczba.");
    }
}

Pieniadze wczytajBilans(){
    ifstream plik(PLIK);
    string tekst;
    if(!plik or !getline(plik, tekst)){
        throw runtime_error("Nie można odczytać "+PLIK+".");
    }
    while(!tekst.empty() and (tekst.back()=='\r' or tekst.back()==' ' or tekst.back()=='\t')){
        tekst.pop_back();
    }
    while(!tekst.empty() and (tekst.front()==' ' or tekst.front()=='\t')){
        tekst.erase(0,1);
    }
    Pieniadze bilans=tekstNaLiczbe(tekst);
    if(bilans>LIMIT){
        throw runtime_error("Bilans w pliku przekracza limit ("+to_string(LIMIT)+"). Popraw go.");
    }
    return bilans;
}

void zapiszBilans(Pieniadze bilans){
    ofstream plik(PLIK);
    if(!plik){
        throw runtime_error("Nie można zapisać "+PLIK+".");
    }
    plik<<bilans<<'\n';
    plik.flush();
    if(!plik){
        throw runtime_error("Błąd zapisu bilansu.");
    }
}
Pieniadze wczytajStawke(Pieniadze bilans){
    cout<<"\nTwój bilans: "<<bilans<<"\nPodaj stawkę (minimum "<<MIN_STAWKA<< ", 0 = wyjście): ";
    string tekst;
    if(!getline(cin,tekst)){
        return 0;
    }
    Pieniadze stawka=tekstNaLiczbe(tekst);

    if(stawka==0) return 0;
    if(stawka<MIN_STAWKA){
        throw runtime_error("Minimalna stawka to "+to_string(MIN_STAWKA)+".");
    }
    if(stawka>bilans) {
        throw runtime_error("Nie masz wystarczającej ilości pieniędzy.");
    }
    return stawka;
}

int losuj(mt19937_64& generator, int minimum, int maksimum){
    uniform_int_distribution<int> rozklad(minimum, maksimum);
    return rozklad(generator);
}

int wczytajLiczbe(int minimum, int maksimum){
    cout<<"Wybierz liczbę od "<<minimum<<" do "<<maksimum<<": ";
    string tekst;
    if (!getline(cin, tekst)) {
        throw runtime_error("Nie udało się odczytać wyboru.");
    }

    Pieniadze liczba=tekstNaLiczbe(tekst);
    if(liczba<static_cast<Pieniadze>(minimum) or liczba>static_cast<Pieniadze>(maksimum)){
        throw runtime_error("Wybór jest poza zakresem.");
    }
    return static_cast<int>(liczba);
}

Pieniadze zagraj(Pieniadze stawka, mt19937_64& generator) {
    cout<<"\n=== RZUT MONETA ===\n";
    cout<<"1 - Orzel\n2 - Reszka\n";

    int wybor=wczytajLiczbe(1,2);
    int wynik=losuj(generator,1,2);

    cout<<"Wypadło: "<<(wynik==1?"Orzeł":"Reszka")<<'\n';

    if(wybor==wynik){
        cout<<"Wygrana!\n";
        if(stawka>LIMIT/2){
            throw overflow_error("Wygrana przekracza limit.");
        }
        return stawka*2;
    }

    cout<<"Przegrana!\n";
    return 0;
}

int main(){
    Pieniadze bilans=0;

    // Wczytujemy bilans. Przy bledzie mozna poprawic plik i sprobowac ponownie.
    while(1){
        try{
            bilans=wczytajBilans();
            break;
        }
        catch (const exception& blad){
            cout<<blad.what()<<"\nPopraw "<<PLIK<<" i naciśnij Enter (q = wyjście): ";
        }

        string odpowiedz;
        if (!getline(cin, odpowiedz) or odpowiedz=="q" or odpowiedz=="Q"){
            return 1;
        }
    }

    random_device zrodloLosowosci;
    mt19937_64 generator(zrodloLosowosci());

    cout<<"\n=== Orzeł i reszka ===\n";

    while (true){
        if(bilans<MIN_STAWKA){
            cout<<"\nZostało Ci za mało na minimalną stawkę. Bilans zostaje zresetowany do "<<BILANS_PO_RESECIE<<". Pozdrawiam.\n";
            bilans=BILANS_PO_RESECIE;
            try {
                zapiszBilans(bilans);
            }
            catch (const exception& blad) {
                cout<<"Nie udało się zapisać resetu: "<<blad.what()<<'\n';
            }
        }
        try{
            Pieniadze stawka=wczytajStawke(bilans);
            if(stawka==0) break;

            // Gramy na kopii bilansu. Zmieniamy prawdziwy bilans dopiero po zapisie.
            Pieniadze nowyBilans=odejmij(bilans, stawka);
            Pieniadze wyplata=zagraj(stawka, generator);
            nowyBilans=dodaj(nowyBilans,wyplata);

            zapiszBilans(nowyBilans);
            bilans=nowyBilans;

            cout<<"Nowy bilans:"<<bilans<<'\n';
        }
        catch (const overflow_error&){
            cout<<"Bilans zostaje zresetowany do "<<BILANS_PO_RESECIE<<". Pozdrawiam.\n";
            bilans=BILANS_PO_RESECIE;
            try {
                zapiszBilans(bilans);
            }
            catch (const exception& blad) {
                cout<<"Nie udało się zapisać resetu: "<<blad.what()<<'\n';
            }
        }
        catch (const exception& blad) {
            cout<<"\nBłąd: "<<blad.what()<<'\n';
            cout<<"Runda anulowana. Spróbuj jeszcze raz.\n";
        }
    }

    cout<<"\nKoniec gry. Bilans: "<<bilans<<'\n'; 
    return 0;
}
