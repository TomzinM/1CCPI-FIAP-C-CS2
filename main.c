#include <stdio.h>
#include <string.h>
#include <time.h>
#include "cJSON.h"
#include "cJSON.c"
#define FILE_NAME "users.json"

// Aviso: Esse codigo é muito longo por minha própia incompetência, e não sei como fazer ele mais legível quando eu mesmo fico um pouco perdido tentando me achar.
// Infelizmente não tenho tempo suficiente para comentar o que tudo faz, então me desculpa.


// Essa função salva o texto da root no JSON, e então deleta a root em si.
void save_json(cJSON *root) {
    char *out = cJSON_Print(root);
    FILE *f = fopen(FILE_NAME, "w");
    fputs(out, f);
    fclose(f);
    cJSON_Delete(root);
}

// Essa função serve para criar os parâmetros basicos dentro do JSON, com o nome, senha, e os 3 carros que ainda estão vazios.
int sign_up(char *user, char *pass) {
    char buf[4096];
    FILE *f = fopen(FILE_NAME, "r");
    int bytes = fread(buf, 1, sizeof(buf) - 1, f);
    buf[bytes] = '\0';
    fclose(f);

    cJSON *root = cJSON_Parse(buf);
    cJSON *new_user = cJSON_CreateObject();
    cJSON *u;

    cJSON_ArrayForEach(u, root) {
        if (strcmp(cJSON_GetObjectItem(u, "username")->valuestring, user) == 0) {
            printf("\nVoce ja tem uma conta com esse nome.\n\n");
            return 0;
        }
    }
    cJSON_AddStringToObject(new_user, "username", user);
    cJSON_AddStringToObject(new_user, "password", pass);
    cJSON_AddStringToObject(new_user, "carro1", "VAZIO");
    cJSON_AddStringToObject(new_user, "carro2", "VAZIO");
    cJSON_AddStringToObject(new_user, "carro3", "VAZIO");

    cJSON_AddItemToArray(root, new_user);
    
    save_json(root);
    printf("Registered!\n");
    return 1;
}

// Essa função serve para fazer o login, checando sua resposta com a informação posta no JSON no sign_up.
int log_in(char *user, char *pass) {
    char buf[4096];
    FILE *f = fopen(FILE_NAME, "r");
    int bytes = fread(buf, 1, sizeof(buf) - 1, f);
    buf[bytes] = '\0';
    fclose(f);

    cJSON *root = cJSON_Parse(buf);
    cJSON *u;
    cJSON_ArrayForEach(u, root) {
        if (strcmp(cJSON_GetObjectItem(u, "username")->valuestring, user) == 0 &&
            strcmp(cJSON_GetObjectItem(u, "password")->valuestring, pass) == 0) {
            cJSON_Delete(root);
            return 1; 
        }
    }
    cJSON_Delete(root);
    return 0; 
}


// Função da interface principal.
void interface(char *name){
    printf("------------------------------------------\n");
    printf("Bem vindo, %s.\n", name);
    printf("\nEscolha o numero relacionado com as opcoes a seguir para continuar.\n");
    printf("------------------------------------------\n");
    
}

// Função que cria um log de texto das recargas feitas durante uma sessão.
void purchaseLog(char *nome, float price, int condition, int pagamento){
    
    time_t rawtime = time(NULL);
    
    struct tm *timeinfo = localtime(&rawtime);

    int year = timeinfo->tm_year + 1900;
    int month = timeinfo->tm_mon + 1;
    int day = timeinfo->tm_mday;
    int hour = timeinfo->tm_hour;   
    int min = timeinfo->tm_min;     
    int sec = timeinfo->tm_sec;     

    FILE *fptr;

    fptr = fopen("log.txt", "a");

    if (condition == 1){
        fprintf(fptr, "\nRecarga feita com prioridade Solar feita por %s em %d/%d/%d. \nHorario: %d:%d:%d\n", nome, day, month, year, hour, min, sec);
    }
    if (condition == 2){
        fprintf(fptr, "\nRecarga feita com uso de bateria e energia solar feita por %s em %d/%d/%d. \nHorario: %d:%d:%d\n", nome, day, month, year, hour, min, sec);
    }
    if (condition == 3 && pagamento == 1){
        fprintf(fptr, "\nCompra de recarga de R$%.2f feita por %s usando Pix em %d/%d/%d. \nHorario: %d:%d:%d\n", price, nome, day, month, year, hour, min, sec);
    }
    if (condition == 3 && pagamento == 2){
        fprintf(fptr, "\nCompra de recarga de R$%.2f feita por %s usando Cartão de Credito em %d/%d/%d. \nHorario: %d:%d:%d\n", price, nome, day, month, year, hour, min, sec);
    }

    fclose(fptr);

}

// Função de recarga de todos os carros
// Tem 4 modos de prioridade, e apenas o modo 'rapido' custa dinheiro, pois puxa energia da cidade invés de paines solares ou uma bateria.
// Talvez tenha algumas inconsistências com o codigo pois tive que adicionar muita coisa para arrumar os erros que tava causando

char recharge(char *name){
        
    int ch;
    char buf[4096];
    int resposta;
    int recarga = 1;

    time_t rawtime = time(NULL);
    
    struct tm *timeinfo = localtime(&rawtime);

    FILE *f = fopen(FILE_NAME, "r");
    int bytes = fread(buf, 1, sizeof(buf) - 1, f);
    buf[bytes] = '\0';
    fclose(f);

    cJSON *root = cJSON_Parse(buf);

    cJSON *target_user = NULL;
    cJSON *user_element = NULL;
    
    cJSON_ArrayForEach(user_element, root) {
        cJSON *user_obj = cJSON_GetObjectItemCaseSensitive(user_element, "username");
        
        if (user_obj && user_obj->valuestring && strcmp(user_obj->valuestring, name) == 0) {
            target_user = user_element;
            break;
        }
    }

    cJSON *obj_carro1 = cJSON_GetObjectItemCaseSensitive(target_user, "carro1");
    cJSON *obj_carro2 = cJSON_GetObjectItemCaseSensitive(target_user, "carro2");
    cJSON *obj_carro3 = cJSON_GetObjectItemCaseSensitive(target_user, "carro3");

    char *carro1 = obj_carro1->valuestring;
    char *carro2 = obj_carro2->valuestring;
    char *carro3 = obj_carro3->valuestring;

    int carro1_bateria = 0;
    int carro2_bateria = 0;
    int carro3_bateria = 0;
    
    if (strcmp(carro1, "VAZIO") != 0){
        cJSON *obj_bat1 = cJSON_GetObjectItem(target_user, "carro1_bateria");
        carro1_bateria = obj_bat1->valueint;
    }

    if (strcmp(carro2, "VAZIO") != 0){
        cJSON *obj_bat2 = cJSON_GetObjectItem(target_user, "carro2_bateria");
        carro2_bateria = obj_bat2->valueint;
    }

    if (strcmp(carro3, "VAZIO") != 0){
        cJSON *obj_bat3 = cJSON_GetObjectItem(target_user, "carro3_bateria");
        carro3_bateria = obj_bat3->valueint;
    }  

    char carro1_resposta;
    char carro2_resposta;
    char carro3_resposta;

    int hour = timeinfo->tm_hour;   
    int min = timeinfo->tm_min;
    
    float kwh_preco = 1.35;
    int modo_recarga;

    float hourtime = (hour * 60 + min) / 60;

    if (strcmp(carro1, "VAZIO") == 0 && strcmp(carro2, "VAZIO") == 0 && strcmp(carro3, "VAZIO") == 0){
        printf("Por favor registre seu carro(s) primeiro.");
        return 'n';
    }

    while (recarga == 1){
        printf("\n\n== Recarga de Carro ==\n\n");

        printf("1. %s - %d%%\n2. %s - %d%%\n3. %s - %d%%\n4. Sair\n", carro1, carro1_bateria, carro2, carro2_bateria, carro3, carro3_bateria);
        scanf("%d", &resposta);
        while ((ch = getchar()) != '\n' && ch != EOF); 

        if (resposta == 1 && cJSON_HasObjectItem(target_user, "carro1_recarga") == 1){
            printf("Ja recarregou esse carro nessa sessao. Quer fazer novamente? (S/N) ");
            scanf("%c", &carro1_resposta);

            if (carro1_resposta == 'S' || carro1_resposta == 's'){
                cJSON_DeleteItemFromObject(target_user, "carro1_recarga");
            }
            else{
                resposta = 0;
            }
        }

        if (resposta == 2 && cJSON_HasObjectItem(target_user, "carro2_recarga") == 1){
            printf("Ja recarregou esse carro nessa sessao. Quer fazer novamente? (S/N) ");
            scanf("%c", &carro2_resposta);

            if (carro2_resposta == 'S' || carro2_resposta == 's'){
                cJSON_DeleteItemFromObject(target_user, "carro2_recarga");
            }
            else{
                resposta = 0;
            }
        }

        if (resposta == 3 && cJSON_HasObjectItem(target_user, "carro3_recarga") == 1){
            printf("Ja recarregou esse carro nessa sessao. Quer fazer novamente? (S/N) ");
            scanf("%c", &carro3_resposta);

            if (carro3_resposta == 'S' || carro3_resposta == 's'){
                cJSON_DeleteItemFromObject(target_user, "carro3_recarga");
            }
            else{
                resposta = 0;
            }
        }

        if (resposta == 1 && cJSON_HasObjectItem(target_user, "carro1_bateria") != 1){
            printf("Registre esse carro para carregar ele.");
            resposta = 0;
        }

        if (resposta == 2 && cJSON_HasObjectItem(target_user, "carro2_bateria") != 1){
            printf("Registre esse carro para carregar ele.");
            resposta = 0;
        }

        if (resposta == 3 && cJSON_HasObjectItem(target_user, "carro3_bateria") != 1){
            printf("Registre esse carro para carregar ele.");
            resposta = 0;
        }

        switch(resposta){
            case 1:
                ;
                int temp_battery = carro1_bateria;

                cJSON *obj_cap1 = cJSON_GetObjectItem(target_user, "carro1_capacidade");

                float carro1_capacidade = obj_cap1->valueint; 

                if (cJSON_HasObjectItem(target_user, "carro1_recarga") == 1){
                    break;
                }



                printf("Ate qual porcentagem quer carregar?\n");
                scanf("%d", &carro1_bateria);
                while ((ch = getchar()) != '\n' && ch != EOF); 

                if (carro1_bateria > 100 || carro1_bateria < 0 || carro1_bateria < temp_battery){
                    printf("\nBateria invalida.\n");
                    carro1_bateria = temp_battery;
                    break;
                }
                
                
                float bateria_kwh = (carro1_bateria - temp_battery) * (carro1_capacidade / 100);

                printf("Qual modo de recarga quer usar?\n");
                printf("1. Prioridade Solar\n2. Solar + Bateria\n3. Carregamento Rapido\n4. Cancelar\n");
                scanf("%d", &modo_recarga);
                while ((ch = getchar()) != '\n' && ch != EOF); 
                
                switch(modo_recarga){

                    case 1:
                        ;
                        int solar_tempo = 12;
                        float carro1_tempo_recarga = (solar_tempo * bateria_kwh) / 60;
                        char carro1_recarga_resposta_solar;

                        printf("Com energia solar, ira demorar %.2f horas para recarregar %.2f kWh.\n", carro1_tempo_recarga, bateria_kwh);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro1_recarga_resposta_solar);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro1_recarga_resposta_solar == 'S' || carro1_recarga_resposta_solar == 's'){

                            printf("\nRecarga do %s comecada.\n", carro1);
                            purchaseLog(name, 0, 1, 0);
                            cJSON_DeleteItemFromObject(target_user, "carro1_bateria");
                            cJSON_AddNumberToObject(target_user, "carro1_bateria", carro1_bateria);
                            cJSON_AddNumberToObject(target_user, "carro1_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }

                        break;

                    case 2:
                        ;
                        int solar_e_bateria_tempo;
                        
                        if (bateria_kwh < 70){
                            solar_e_bateria_tempo = 3;
                        } 
                        else {
                            solar_e_bateria_tempo = ((3 * 70) + ((bateria_kwh - 70) * 12)) / bateria_kwh;
                        }
                        float carro1_tempo_recarga_2 = (solar_e_bateria_tempo * bateria_kwh) / 60;
                        char carro1_recarga_resposta_solar_e_bateria;

                        printf("Com energia solar e a bateria, ira demorar %.2f horas para recarregar %.2f kWh.\n", carro1_tempo_recarga_2, bateria_kwh);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro1_recarga_resposta_solar_e_bateria);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro1_recarga_resposta_solar_e_bateria == 'S' || carro1_recarga_resposta_solar_e_bateria == 's'){

                            printf("\nRecarga do %s comecada.\n", carro1);
                            purchaseLog(name, 0, 2, 0);
                            cJSON_DeleteItemFromObject(target_user, "carro1_bateria");
                            cJSON_AddNumberToObject(target_user, "carro1_bateria", carro1_bateria);
                            cJSON_AddNumberToObject(target_user, "carro1_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }
                    break;

                    case 3:
                        ;
                        int carregamento_rapido_tempo = 3;
                        float carro1_preco_recarga;
                        char horario_de_recarga;

                        if (bateria_kwh < 70){
                            carro1_preco_recarga = 0; 
                        }
                        else{
                            carro1_preco_recarga = kwh_preco * (bateria_kwh - 70);
                        }

                        float carro1_tempo_recarga_3 = (carregamento_rapido_tempo * bateria_kwh) / 60;
                        char carro1_recarga_resposta_rapida;

                        if ((hourtime < 18.5 || hourtime > 22) && bateria_kwh > 70){
                            printf("Voce quer esperar para fazer recarga durante um periodo mais barato (18:30 - 22:00)? (S/N) ");
                            scanf("%c", &horario_de_recarga);
                            while ((ch = getchar()) != '\n' && ch != EOF);

                            if (horario_de_recarga == 'N' || horario_de_recarga == 'n'){
                                carro1_preco_recarga *= 1.5;
                            }                        
                        }

                        printf("Com carregamento rapido, ira demorar %.2f horas para recarregar %.2f kWh e ira custar %.2f.\n", carro1_tempo_recarga_3, bateria_kwh, carro1_preco_recarga);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro1_recarga_resposta_rapida);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro1_recarga_resposta_rapida == 'S' || carro1_recarga_resposta_rapida == 's'){

                            int resposta_pagamento;

                            if (cJSON_HasObjectItem(target_user, "chavePix") == 1 && cJSON_HasObjectItem(target_user, "cartaoEmpresa") == 1){
                                printf("Quer pagar com o seu pix, ou o cartao de credito? (1/2)");
                                scanf("%d", &resposta_pagamento);
                                while ((ch = getchar()) != '\n' && ch != EOF);

                            }
                            
                            else if (cJSON_HasObjectItem(target_user, "chavePix") == 1){
                                resposta_pagamento = 1;
                            }

                            else {
                                resposta_pagamento = 2;
                            }
                            
                            if (resposta_pagamento != 2 && resposta_pagamento != 1){
                                printf("Opcao de pagamento invalida.");
                                break;
                            }
                            printf("\nRecarga do %s comecada.\n", carro1);
                            purchaseLog(name, carro1_preco_recarga, 3, resposta_pagamento);
                            cJSON_DeleteItemFromObject(target_user, "carro1_bateria");
                            cJSON_AddNumberToObject(target_user, "carro1_bateria", carro1_bateria);
                            cJSON_AddNumberToObject(target_user, "carro1_recarga", 1);
                            save_json(root);
                            return 's';
                        }
                    break;
                    
                    case 4:
                        break;
                    default:
                        break;
                }

                
                


            case 2:
                ;
                int temp_battery_2;

                if (temp_battery_2 < carro2_bateria){
                    break;
                }


                temp_battery_2 = carro2_bateria;


                cJSON *obj_cap2 = cJSON_GetObjectItem(target_user, "carro2_capacidade");

                float carro2_capacidade = obj_cap2->valueint; 

                if (cJSON_HasObjectItem(target_user, "carro2_recarga") == 1){
                    break;
                }

                printf("Ate qual porcentagem quer carregar?\n");
                scanf("%d", &carro2_bateria);
                while ((ch = getchar()) != '\n' && ch != EOF); 

                float bateria_kwh_2 = (carro2_bateria - temp_battery_2) * (carro2_capacidade / 100);

                if (carro2_bateria > 100 || carro2_bateria < 0 || carro2_bateria < temp_battery_2){
                    printf("\nBateria invalida.\n");
                    carro2_bateria = temp_battery;
                    break;
                }
                


                printf("Qual modo de recarga quer usar?\n");
                printf("1. Prioridade Solar\n2. Solar + Bateria\n3. Carregamento Rapido\n4. Cancelar\n");
                scanf("%d", &modo_recarga);
                while ((ch = getchar()) != '\n' && ch != EOF); 
                
                switch(modo_recarga){

                    case 1:
                        ;
                        int solar_tempo = 12;
                        float carro2_tempo_recarga = (solar_tempo * bateria_kwh_2) / 60;
                        char carro2_recarga_resposta_solar;

                        printf("Com energia solar, ira demorar %.2f horas para recarregar %.2f kWh.\n", carro2_tempo_recarga, bateria_kwh_2);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro2_recarga_resposta_solar);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro2_recarga_resposta_solar == 'y' || carro2_recarga_resposta_solar == 'Y'){
                            printf("\nRecarga do %s comecada.\n", carro2);
                            purchaseLog(name, 0, 1, 0);
                            cJSON_DeleteItemFromObject(target_user, "carro2_bateria");
                            cJSON_AddNumberToObject(target_user, "carro2_bateria", carro2_bateria);
                            cJSON_AddNumberToObject(target_user, "carro2_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }

                        break;

                    case 2:
                        ;
                        int solar_e_bateria_tempo;
                        
                        if (bateria_kwh_2 < 70){
                            solar_e_bateria_tempo = 3;
                        } 
                        else {
                            solar_e_bateria_tempo = ((3 * 70) + ((bateria_kwh_2 - 70) * 12)) / bateria_kwh_2;
                        }
                        float carro2_tempo_recarga_2 = (solar_e_bateria_tempo * bateria_kwh_2) / 60;
                        char carro2_recarga_resposta_solar_e_bateria;

                        printf("Com energia solar e a bateria, ira demorar %.2f horas para recarregar %.2f kWh.\n", carro2_tempo_recarga_2, bateria_kwh_2);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro2_recarga_resposta_solar_e_bateria);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro2_recarga_resposta_solar_e_bateria == 'S' || carro2_recarga_resposta_solar_e_bateria == 's'){

                            printf("\nRecarga do %s comecada.\n", carro2);
                            purchaseLog(name, 0, 2, 0);
                            cJSON_DeleteItemFromObject(target_user, "carro2_bateria");
                            cJSON_AddNumberToObject(target_user, "carro2_bateria", carro2_bateria);
                            cJSON_AddNumberToObject(target_user, "carro2_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }
                    break;

                    case 3:
                        ;
                        int carregamento_rapido_tempo = 3;
                        float carro2_preco_recarga;
                        char horario_de_recarga;


                        if (bateria_kwh_2 < 70){
                            carro2_preco_recarga = 0; 
                        }
                        else{
                            carro2_preco_recarga = kwh_preco * (bateria_kwh_2 - 70);
                        }

                        float carro2_tempo_recarga_3 = (carregamento_rapido_tempo * bateria_kwh_2) / 60;
                        char carro2_recarga_resposta_rapida;

                        if ((hourtime < 18.5 || hourtime > 22) && bateria_kwh_2 > 70){
                            printf("Voce quer esperar para fazer recarga durante um periodo mais barato (18:30 - 22:00)? (S/N) ");
                            scanf("%c", &horario_de_recarga);
                            while ((ch = getchar()) != '\n' && ch != EOF);

                            if (horario_de_recarga == 'N' || horario_de_recarga == 'n'){
                                carro2_preco_recarga *= 1.5;
                            }                        
                        }

                        printf("Com carregamento rapido, ira demorar %.2f horas para recarregar %.2f kWh e ira custar %.2f.\n", carro2_tempo_recarga_3, bateria_kwh_2, carro2_preco_recarga);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro2_recarga_resposta_rapida);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro2_recarga_resposta_rapida == 'S' || carro2_recarga_resposta_rapida == 's'){

                            int resposta_pagamento;

                            if (cJSON_HasObjectItem(target_user, "chavePix") == 1 && cJSON_HasObjectItem(target_user, "cartaoEmpresa") == 1){
                                printf("Quer pagar com o seu pix, ou o cartao de credito? (1/2)");
                                scanf("%d", &resposta_pagamento);
                                while ((ch = getchar()) != '\n' && ch != EOF);

                            }
                            
                            else if (cJSON_HasObjectItem(target_user, "chavePix") == 1){
                                resposta_pagamento = 1;
                            }

                            else {
                                resposta_pagamento = 2;
                            }
                            
                            if (resposta_pagamento != 2 && resposta_pagamento != 1){
                                printf("Opcao de pagamento invalida.");
                                break;
                            }
                            printf("\nRecarga do %s comecada.\n", carro1);
                            purchaseLog(name, carro2_preco_recarga, 3, resposta_pagamento);
                            cJSON_DeleteItemFromObject(target_user, "carro2_bateria");
                            cJSON_AddNumberToObject(target_user, "carro2_bateria", carro2_bateria);
                            cJSON_AddNumberToObject(target_user, "carro2_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }

                    
                    case 4:
                        break;

                }
            
            case 3: 
                ;
                int temp_battery_3 = carro3_bateria;

                cJSON *obj_cap3 = cJSON_GetObjectItem(target_user, "carro3_capacidade");

                float carro3_capacidade = obj_cap3->valueint; 

                if (cJSON_HasObjectItem(target_user, "carro3_recarga") == 1){
                    break;
                }

                printf("Ate qual porcentagem quer carregar?\n");
                scanf("%d", &carro3_bateria);
                while ((ch = getchar()) != '\n' && ch != EOF); 

                float bateria_kwh_3 = (carro3_bateria - temp_battery_3) * (carro3_capacidade / 100);

                if (carro3_bateria > 100 || carro3_bateria < 0 || carro3_bateria < temp_battery_3){
                    printf("\nBateria invalida.\n");
                    carro3_bateria = temp_battery_3;
                    break;
                }
                
            

                printf("Qual modo de recarga quer usar?\n");
                printf("1. Prioridade Solar\n2. Solar + Bateria\n3. Carregamento Rapido\n4. Cancelar\n");
                scanf("%d", &modo_recarga);
                while ((ch = getchar()) != '\n' && ch != EOF); 
                
                switch(modo_recarga){

                    case 1:
                        ;
                        int solar_tempo = 12;
                        float carro3_tempo_recarga = (solar_tempo * bateria_kwh_3) / 60;
                        char carro3_recarga_resposta_solar = 'N';

                        printf("Com energia solar, ira demorar %.2f horas para recarregar %.2f kWh.\n", carro3_tempo_recarga, bateria_kwh_3);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro3_recarga_resposta_solar);

                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro3_recarga_resposta_solar == 'S' || carro3_recarga_resposta_solar == 's'){
                            printf("\nRecarga do %s começada.\n", carro3);
                            purchaseLog(name, 0, 1, 0);
                            cJSON_DeleteItemFromObject(target_user, "carro3_bateria");
                            cJSON_AddNumberToObject(target_user, "carro3_bateria", carro3_bateria);
                            cJSON_AddNumberToObject(target_user, "carro3_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }

                        break;

                    case 2:
                        ;
                        int solar_e_bateria_tempo;
                        
                        if (bateria_kwh_3 < 70){
                            solar_e_bateria_tempo = 3;
                        } 
                        else {
                            solar_e_bateria_tempo = ((3 * 70) + ((bateria_kwh_3 - 70) * 12)) / bateria_kwh_3;
                        }
                        float carro3_tempo_recarga_2 = (solar_e_bateria_tempo * bateria_kwh_3) / 60;
                        char carro3_recarga_resposta_solar_e_bateria;

                        printf("Com energia solar e a bateria, ira demorar %.2f horas para recarregar %.2f kWh.\n", carro3_tempo_recarga_2, bateria_kwh_3);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro3_recarga_resposta_solar_e_bateria);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro3_recarga_resposta_solar_e_bateria == 'S' || carro3_recarga_resposta_solar_e_bateria == 's'){

                            printf("\nRecarga do %s comecada.\n", carro3);
                            purchaseLog(name, 0, 2, 0);
                            cJSON_DeleteItemFromObject(target_user, "carro3_bateria");
                            cJSON_AddNumberToObject(target_user, "carro3_bateria", carro3_bateria);
                            cJSON_AddNumberToObject(target_user, "carro3_recarga", 1);
                            save_json(root);
                            return 's';
                        }
                        break;

                    case 3:
                        ;
                        int carregamento_rapido_tempo = 3;
                        float carro3_preco_recarga;
                        int horario_de_recarga;

                        if (bateria_kwh_3 < 70){
                            carro3_preco_recarga = 0; 
                        }
                        else{
                            carro3_preco_recarga = kwh_preco * (bateria_kwh_3 - 70);
                        }

                        float carro3_tempo_recarga_3 = (carregamento_rapido_tempo * bateria_kwh_3) / 60;
                        char carro3_recarga_resposta_rapido;

                        if ((hourtime < 18.5 || hourtime > 22) && bateria_kwh_3 > 70){
                            printf("Voce quer esperar para fazer recarga durante um periodo mais barato (18:30 - 22:00)? (S/N) ");
                            scanf("%d", &horario_de_recarga);
                            while ((ch = getchar()) != '\n' && ch != EOF);

                            if (horario_de_recarga == 'N' || horario_de_recarga == 'n'){
                                carro3_preco_recarga *= 1.5;
                            }                        
                        }

                        printf("Com carregamento rapido, ira demorar %.2f horas para recarregar %.2f kWh e ira custar %.2f.\n", carro3_tempo_recarga_3, bateria_kwh_3, carro3_preco_recarga);
                        printf("Tudo certo com isso? (S/N) ");
                        scanf("%c", &carro3_recarga_resposta_rapido);
                        while ((ch = getchar()) != '\n' && ch != EOF); 

                        if (carro3_recarga_resposta_rapido == 'S' || carro3_recarga_resposta_rapido == 's'){

                            int resposta_pagamento;

                            if (cJSON_HasObjectItem(target_user, "chavePix") == 1 && cJSON_HasObjectItem(target_user, "cartaoEmpresa") == 1){
                                printf("Quer pagar com o seu pix, ou o cartao de credito? (1/2) ");
                                scanf("%d", &resposta_pagamento);
                                while ((ch = getchar()) != '\n' && ch != EOF); 


                            }
                            
                            else if (cJSON_HasObjectItem(target_user, "chavePix") == 1){
                                resposta_pagamento = 1;
                            }

                            else {
                                resposta_pagamento = 2;
                            }
                            
                            if (resposta_pagamento != 2 && resposta_pagamento != 1){
                                printf("Opcao de pagamento invalida.");
                                break;
                            }
                            printf("\nRecarga do %s comecada.\n", carro1);
                            purchaseLog(name, carro3_preco_recarga, 3, resposta_pagamento);
                            cJSON_DeleteItemFromObject(target_user, "carro3_bateria");
                            cJSON_AddNumberToObject(target_user, "carro3_bateria", carro3_bateria);
                            cJSON_AddNumberToObject(target_user, "carro3_recarga", 1);
                            save_json(root);
                            return 's';
                            break;
                        }

                    
                    case 4:
                        break;

                }

            case 4:
                recarga = 0;
                break;
            default:
                break;

            }

        }

    return 0;

}


// Funcão que adiciona informação de pagamento, sem registrar isso não tem como usar a recarga rápida.
void pagamento(char *user, char *pass){
    int pagamento;
    char buf[4096];
    char cpf[13];
    char pass2[100];
    int ch;
    char novoregistro;

    FILE *f = fopen(FILE_NAME, "r");
    int bytes = fread(buf, 1, sizeof(buf) - 1, f);
    buf[bytes] = '\0';
    fclose(f);

    cJSON *root = cJSON_Parse(buf);

    cJSON *target_user = NULL;
    cJSON *user_element = NULL;
    
    cJSON_ArrayForEach(user_element, root) {
        cJSON *user_obj = cJSON_GetObjectItemCaseSensitive(user_element, "username");
        
        if (user_obj && user_obj->valuestring && strcmp(user_obj->valuestring, user) == 0) {
            target_user = user_element;
            break;
        }
    }

    cJSON_DeleteItemFromObject(target_user, "cpf");

    printf("Qual forma de pagamento quer usar para o sistema GoodWe?\n1 - Pix\n2 - Cartao de Credito\n");
    scanf("%d",&pagamento);
    while ((ch = getchar()) != '\n' && ch != EOF); 


    switch(pagamento){
        case 1:
             if (cJSON_HasObjectItem(target_user, "chavePix")){
                printf("Sua informacao ja esta registrada. Quer registrar novamente? (S/N)\n");
                scanf("%c", &novoregistro);
                while ((ch = getchar()) != '\n' && ch != EOF); 

                if (novoregistro == 'S' || novoregistro == 's'){
                    printf("Escreva sua senha para registrar novamente:\n");
                    fgets(pass2, sizeof(pass2), stdin);
                    pass2[strcspn(pass2, "\n")] = '\0';

                    if (strcmp(pass2, pass) != 0){
                        printf("Senha errada.");
                        break;
                    }
                    else {
                        cJSON_DeleteItemFromObject(target_user, "chavePix");      
                    }
                }
            }
            break;
        case 2:

            if (cJSON_HasObjectItem(target_user, "cartaoEmpresa")){
                printf("Sua informacao ja esta registrada. Quer registrar novamente? (S/N) ");
                scanf("%c", &novoregistro);
                while ((ch = getchar()) != '\n' && ch != EOF); 

                if (novoregistro == 'S' || novoregistro == 's'){
                    printf("Escreva sua senha para registrar novamente: ");
                    fgets(pass2, sizeof(pass2), stdin);
                    pass2[strcspn(pass2, "\n")] = '\0';

                    if (strcmp(pass2, pass) != 0){
                        printf("Senha errada.\n");
                        break;
                    }
                    else {
                        cJSON_DeleteItemFromObject(target_user, "cartaoEmpresa");
                        cJSON_DeleteItemFromObject(target_user, "cartaoNumero");
                        cJSON_DeleteItemFromObject(target_user, "cartaoPin");
                        cJSON_DeleteItemFromObject(target_user, "cartaoData");
                        cJSON_DeleteItemFromObject(target_user, "cartaoCep");              
                    }
                }
            }
            break;
    }
    
    
    printf("Qual seu CPF? \n");
    fgets(cpf, sizeof(cpf), stdin);
    cpf[strcspn(cpf, "\n")] = '\0';
    if (strlen(cpf) != 11){
        printf("CPF Invalido, numero de digitos incorreto.\n");
        cJSON_Delete(root); 
        return;
    }

    cJSON_AddStringToObject(target_user, "cpf", cpf);


    switch(pagamento){
        case 1:
            while ((ch = getchar()) != '\n' && ch != EOF); 
            char chave[100];      

            printf("Qual e sua chave do Pix?");
            fgets(chave, sizeof(chave), stdin);
            chave[strcspn(chave, "\n")] = '\0';

            cJSON_AddStringToObject(target_user, "chavePix", chave);
            save_json(root);

            break;

        case 2: 
            ;
            char cartaoEmpresa[100];
            char cartaoNumero[18];
            char cartaoPin[6];
            char cartaoData[9];
            char cartaoCep[11];


            printf("Qual empresa e a operadora do seu cartao? ");
            fgets(cartaoEmpresa, sizeof(cartaoEmpresa), stdin);
            cartaoEmpresa[strcspn(cartaoEmpresa, "\n")] = '\0';
            
            printf("Numero da frente do cartao: ");
            fgets(cartaoNumero, sizeof(cartaoNumero), stdin);
            cartaoNumero[strcspn(cartaoNumero, "\n")] = '\0';

            printf("Numero pin do cartao: ");
            fgets(cartaoPin, sizeof(cartaoPin), stdin);
            cartaoPin[strcspn(cartaoPin, "\n")] = '\0';

            printf("Data de expiracao: (MM/YYYY inclua a barra) ");
            fgets(cartaoData, sizeof(cartaoData), stdin);
            cartaoData[strcspn(cartaoData, "\n")] = '\0';

            printf("CEP: (00000-000 inclua o hifen) ");
            fgets(cartaoCep, sizeof(cartaoCep), stdin);
            cartaoCep[strcspn(cartaoCep, "\n")] = '\0';

                cJSON_AddStringToObject(target_user, "cartaoEmpresa", cartaoEmpresa);
                cJSON_AddStringToObject(target_user, "cartaoNumero", cartaoNumero);
                cJSON_AddStringToObject(target_user, "cartaoPin", cartaoPin);
                cJSON_AddStringToObject(target_user, "cartaoData", cartaoData);
                cJSON_AddStringToObject(target_user, "cartaoCep", cartaoCep);
                save_json(root);
            break;

        default:
            printf("Opcao invalida.\n");
            cJSON_Delete(root);
            return;
    }

}

// Essa função registra os carros, e demonstra a informação deles.
// A parte de atualizar a bateria é para simular o uso do carro e a drenagem natural, para poder testar a função de recarga novamente.
int carro(char *user){
    char buf[32768];

    char carro1_buf[100] = "VAZIO";
    char carro2_buf[100] = "VAZIO";
    char carro3_buf[100] = "VAZIO";

    char *carro1;
    char *carro2;
    char *carro3;
    int escolha;
    int carro = 1;
    int ch;

    while (carro == 1){

        FILE *f = fopen(FILE_NAME, "r");
        int bytes = fread(buf, 1, sizeof(buf) - 1, f);
        buf[bytes] = '\0';
        fclose(f);

        cJSON *root = cJSON_Parse(buf);

        cJSON *target_user = NULL;
        cJSON *user_element = NULL;
        
        cJSON_ArrayForEach(user_element, root) {
            cJSON *user_obj = cJSON_GetObjectItemCaseSensitive(user_element, "username");
            
            if (user_obj && user_obj->valuestring && strcmp(user_obj->valuestring, user) == 0) {
                target_user = user_element;
                break;
            }
        }


        cJSON *obj_carro1 = cJSON_GetObjectItemCaseSensitive(target_user, "carro1");
        cJSON *obj_carro2 = cJSON_GetObjectItemCaseSensitive(target_user, "carro2");
        cJSON *obj_carro3 = cJSON_GetObjectItemCaseSensitive(target_user, "carro3");

        carro1 = obj_carro1->valuestring;
        carro2 = obj_carro2->valuestring;
        carro3 = obj_carro3->valuestring;
        

        printf("\n== Informacao de carros ==\n\n");
        
        printf("1. %s\n2. %s\n3. %s\n4. Sair\n", carro1, carro2, carro3);
        scanf("%d", &escolha);
        while ((ch = getchar()) != '\n' && ch != EOF);
        
        switch(escolha){
            case 1:

                if (strcmp(carro1, "VAZIO") != 0){

                    int carro1_resposta = 0;

                    cJSON *obj_marca1 = cJSON_GetObjectItem(target_user, "carro1_marca");
                    cJSON *obj_cap1 = cJSON_GetObjectItem(target_user, "carro1_capacidade");
                    cJSON *obj_aut1 = cJSON_GetObjectItem(target_user, "carro1_autonomia");
                    cJSON *obj_bat1 = cJSON_GetObjectItem(target_user, "carro1_bateria");

                    char *carro1_marca_json = obj_marca1->valuestring;
                    float carro1_capacidade_json = obj_cap1->valueint; 
                    float carro1_autonomia_json = obj_aut1->valueint;
                    int carro1_bateria_json = obj_bat1->valueint;
                    int carro1_redefinir = 0;
                    float carro1_distancia = carro1_autonomia_json / carro1_capacidade_json;

                    while (carro1_resposta != 3){

                        printf("\n\n== %s ==\n\n", carro1);
                        printf("Carro da marca \"%s\"\n", carro1_marca_json);
                        printf("Capacidade total: %.2f kWh\n", carro1_capacidade_json);
                        printf("Eficiencia do carro: %.2f km/kWh\n", carro1_distancia);
                        printf("Bateria Atual: %d%%\n", carro1_bateria_json);

                        printf("\n1. Redefinir informacoes\n2. Atualizacao de bateria\n3. Sair\n");
                        scanf("%d", &carro1_resposta);
                        while ((ch = getchar()) != '\n' && ch != EOF);
                        
                        switch(carro1_resposta){
                            case 1:
                                carro1_redefinir = 1;
                                carro1_resposta = 3;
                                break;
                            case 2:
                                ;
                                int temp_bateria = carro1_bateria_json;

                                printf("Qual sua nova bateria atual? ");
                                scanf("%d", &carro1_bateria_json);
                                while ((ch = getchar()) != '\n' && ch != EOF);

                                if (carro1_bateria_json > 100 || carro1_bateria_json < 0){
                                    printf("Numero invalido");
                                    carro1_bateria_json = temp_bateria;
                                    break;
                                }

                                cJSON_DeleteItemFromObject(target_user, "carro1_bateria");
                                cJSON_AddNumberToObject(target_user, "carro1_bateria", carro1_bateria_json);
                                save_json(root);
                                carro1_resposta = 3;
                                break;
                
                            case 3:
                                break;

                            default:
                                break;

                        }
                    
                    
                    }
                if (carro1_redefinir != 1){
                        break;
                }
            }

                char carro1_marca[100];
                float carro1_capacidade;
                float carro1_autonomia;
                int carro1_bateria;


                printf("Qual o nome do carro que quer registrar? ");
                fgets(carro1_buf, sizeof(carro1_buf), stdin);
                carro1_buf[strcspn(carro1_buf, "\n")] = '\0';

                printf("Qual e a marca do carro? ");
                fgets(carro1_marca, sizeof(carro1_marca), stdin);
                carro1_marca[strcspn(carro1_marca, "\n")] = '\0';

                printf("Qual a capacidade de energia do carro em KWh? ");
                scanf("%f", &carro1_capacidade);
                while ((ch = getchar()) != '\n' && ch != EOF);

                printf("Qual a autonomia total do carro com a carga cheia (em km)? ");
                scanf("%f", &carro1_autonomia);
                while ((ch = getchar()) != '\n' && ch != EOF);

                printf("Qual a bateria atual do carro? ");
                scanf("%d", &carro1_bateria);
                while ((ch = getchar()) != '\n' && ch != EOF);
                       
                if (carro1_bateria > 100 || carro1_bateria < 0){
                    printf("Numero invalido");
                    break;
                }

                cJSON_DeleteItemFromObject(target_user, "carro1");
                cJSON_DeleteItemFromObject(target_user, "carro1_marca");
                cJSON_DeleteItemFromObject(target_user, "carro1_capacidade");
                cJSON_DeleteItemFromObject(target_user, "carro1_autonomia");
                cJSON_DeleteItemFromObject(target_user, "carro1_bateria");

                cJSON_AddStringToObject(target_user, "carro1", carro1_buf);
                cJSON_AddStringToObject(target_user, "carro1_marca", carro1_marca);
                cJSON_AddNumberToObject(target_user, "carro1_capacidade", carro1_capacidade);
                cJSON_AddNumberToObject(target_user, "carro1_autonomia", carro1_autonomia);
                cJSON_AddNumberToObject(target_user, "carro1_bateria", carro1_bateria);
                save_json(root);
                break;

            case 2:
                if (strcmp(carro2, "VAZIO") != 0){

                    int carro2_resposta = 0;

                    cJSON *obj_marca2 = cJSON_GetObjectItem(target_user, "carro2_marca");
                    cJSON *obj_cap2 = cJSON_GetObjectItem(target_user, "carro2_capacidade");
                    cJSON *obj_aut2 = cJSON_GetObjectItem(target_user, "carro2_autonomia");
                    cJSON *obj_bat2 = cJSON_GetObjectItem(target_user, "carro2_bateria");

                    char *carro2_marca_json = obj_marca2->valuestring;
                    float carro2_capacidade_json = obj_cap2->valueint;
                    float carro2_autonomia_json = obj_aut2->valueint;
                    int carro2_bateria_json = obj_bat2->valueint;
                    int carro2_redefinir = 0;
                    float carro2_distancia = carro2_capacidade_json / carro2_autonomia_json;

                    while (carro2_resposta != 3){

                        printf("\n\n== %s ==\n\n", carro2);
                        printf("Carro da marca \"%s\"\n", carro2_marca_json);
                        printf("Capacidade total: %.2f kWh\n", carro2_capacidade_json);
                        printf("Eficiencia do carro: %.2f km/kWh\n", carro2_distancia);
                        printf("Bateria Atual: %d%%\n", carro2_bateria_json);

                        printf("\n1. Redefinir informacoes\n2. Atualizacao de bateria\n3. Sair\n");
                        scanf("%d", &carro2_resposta);
                        while ((ch = getchar()) != '\n' && ch != EOF);
                        
                        switch(carro2_resposta){
                            case 1:
                                carro2_redefinir = 1;
                                carro2_resposta = 3;
                                break;
                            case 2:
                                ;
                                int temp_bateria = carro2_bateria_json;

                                printf("Qual sua nova bateria atual? ");
                                scanf("%d", &carro2_bateria_json);
                                while ((ch = getchar()) != '\n' && ch != EOF);

                                if (carro2_bateria_json > 100 || carro2_bateria_json < 0){
                                    printf("Numero invalido");
                                    carro2_bateria_json = temp_bateria;
                                    break;
                                }


                                cJSON_DeleteItemFromObject(target_user, "carro2_bateria");
                                cJSON_AddNumberToObject(target_user, "carro2_bateria", carro2_bateria_json);
                                save_json(root);
                                carro2_resposta = 3;
                                break;
                
                            case 3:
                                break;

                            default:
                                break;

                        }
                    
                    }
                    if (carro2_redefinir != 1){
                        break;
                }
            }

                char carro2_marca[100];
                float carro2_capacidade;
                float carro2_autonomia;
                int carro2_bateria;


                printf("Qual o nome do carro que quer registrar? ");
                fgets(carro2_buf, sizeof(carro2_buf), stdin);
                carro2_buf[strcspn(carro2_buf, "\n")] = '\0';

                printf("Qual e a marca do carro? ");
                fgets(carro2_marca, sizeof(carro2_marca), stdin);
                carro2_marca[strcspn(carro2_marca, "\n")] = '\0';

                printf("Qual a capacidade de energia do carro em KWh? ");
                scanf("%f", &carro2_capacidade);
                while ((ch = getchar()) != '\n' && ch != EOF);

                printf("Qual a autonomia total do carro com a carga cheia (em km)? ");
                scanf("%f", &carro2_autonomia);
                while ((ch = getchar()) != '\n' && ch != EOF);

                printf("Qual a bateria atual do carro? ");
                scanf("%d", &carro2_bateria);
                while ((ch = getchar()) != '\n' && ch != EOF);

                if (carro2_bateria > 100 || carro2_bateria < 0){
                    printf("Numero invalido");
                    break;
                }

                cJSON_DeleteItemFromObject(target_user, "carro2");
                cJSON_DeleteItemFromObject(target_user, "carro2_marca");
                cJSON_DeleteItemFromObject(target_user, "carro2_capacidade");
                cJSON_DeleteItemFromObject(target_user, "carro2_autonomia");
                cJSON_DeleteItemFromObject(target_user, "carro2_bateria");

                cJSON_AddStringToObject(target_user, "carro2", carro2_buf);
                cJSON_AddStringToObject(target_user, "carro2_marca", carro2_marca);
                cJSON_AddNumberToObject(target_user, "carro2_capacidade", carro2_capacidade);
                cJSON_AddNumberToObject(target_user, "carro2_autonomia", carro2_autonomia);
                cJSON_AddNumberToObject(target_user, "carro2_bateria", carro2_bateria);
                save_json(root);

                break;

            case 3:
                if (strcmp(carro3, "VAZIO") != 0){

                    int carro3_resposta = 0;

                    cJSON *obj_marca3 = cJSON_GetObjectItem(target_user, "carro3_marca");
                    cJSON *obj_cap3 = cJSON_GetObjectItem(target_user, "carro3_capacidade");
                    cJSON *obj_aut3 = cJSON_GetObjectItem(target_user, "carro3_autonomia");
                    cJSON *obj_bat3 = cJSON_GetObjectItem(target_user, "carro3_bateria");

                    char *carro3_marca_json = obj_marca3->valuestring;
                    float carro3_capacidade_json = obj_cap3->valueint;
                    float carro3_autonomia_json = obj_aut3->valueint;
                    int carro3_bateria_json = obj_bat3->valueint;
                    int carro3_redefinir = 0;
                    float carro3_distancia = carro3_autonomia_json / carro3_capacidade_json;

                    while (carro3_resposta != 3){

                        printf("\n\n== %s ==\n\n", carro3);
                        printf("Carro da marca \"%s\"\n", carro3_marca_json);
                        printf("Capacidade total: %.2f kWh\n", carro3_capacidade_json);
                        printf("Eficiencia do carro: %.2f km/kWh\n", carro3_distancia);
                        printf("Bateria Atual: %d%%\n", carro3_bateria_json);

                        printf("\n1. Redefinir informacoes\n2. Atualizacao de bateria\n3. Sair\n");
                        scanf("%d", &carro3_resposta);
                        while ((ch = getchar()) != '\n' && ch != EOF);
                        
                        switch(carro3_resposta){
                            case 1:
                                carro3_redefinir = 1;
                                carro3_resposta = 3;
                                break;
                            case 2:
                                ;
                                int temp_bateria = carro3_bateria_json;

                                printf("Qual sua nova bateria atual? ");
                                scanf("%d", &carro3_bateria_json);
                                while ((ch = getchar()) != '\n' && ch != EOF);

                                if (carro3_bateria_json > 100 || carro3_bateria_json < 0){
                                    printf("Numero invalido");
                                    carro3_bateria_json = temp_bateria;
                                    break;
                }

                                cJSON_DeleteItemFromObject(target_user, "carro3_bateria");
                                cJSON_AddNumberToObject(target_user, "carro3_bateria", carro3_bateria_json);
                                save_json(root);
                                carro3_resposta = 3;
                                break;
                
                            case 3:
                                break;

                            default:
                                break;

                        }
                    
                    }
                    if (carro3_redefinir != 1){
                        break;
                }
            }

                char carro3_marca[100];
                int carro3_capacidade;
                int carro3_autonomia;
                int carro3_bateria;


                printf("Qual o nome do carro que quer registrar? ");
                fgets(carro3_buf, sizeof(carro3_buf), stdin);
                carro3_buf[strcspn(carro3_buf, "\n")] = '\0';

                printf("Qual e a marca do carro? ");
                fgets(carro3_marca, sizeof(carro3_marca), stdin);
                carro3_marca[strcspn(carro3_marca, "\n")] = '\0';

                printf("Qual a capacidade de energia do carro em KWh? ");
                scanf("%d", &carro3_capacidade);
                while ((ch = getchar()) != '\n' && ch != EOF);

                printf("Qual a autonomia total do carro com a carga cheia (em km)? ");
                scanf("%d", &carro3_autonomia);
                while ((ch = getchar()) != '\n' && ch != EOF);

                printf("Qual a bateria atual do carro? ");
                scanf("%d", &carro3_bateria);
                while ((ch = getchar()) != '\n' && ch != EOF);
                
                if (carro3_bateria > 100 || carro3_bateria < 0){
                    printf("Numero invalido");
                    break;
                }

                cJSON_DeleteItemFromObject(target_user, "carro3");
                cJSON_DeleteItemFromObject(target_user, "carro3_marca");
                cJSON_DeleteItemFromObject(target_user, "carro3_capacidade");
                cJSON_DeleteItemFromObject(target_user, "carro3_autonomia");
                cJSON_DeleteItemFromObject(target_user, "carro3_bateria");

                cJSON_AddStringToObject(target_user, "carro3", carro3_buf);
                cJSON_AddStringToObject(target_user, "carro3_marca", carro3_marca);
                cJSON_AddNumberToObject(target_user, "carro3_capacidade", carro3_capacidade);
                cJSON_AddNumberToObject(target_user, "carro3_autonomia", carro3_autonomia);
                cJSON_AddNumberToObject(target_user, "carro3_bateria", carro3_bateria);
                save_json(root);
                break;

            case 4:
                carro = 0;
                break;

            default:
                break;
            
        }
    }
    


    return 0;
}

// Função principal que chama as outras.
int main(){

    int processoCarregador = 0;
    int opcao1;
    int opcao2;
    char senha[100];
    char nome[100] = "???";
    int ch;
    int registro = 1;

    while (registro == 1){
        printf("=== BEM VINDO ===\n1. Cadastrar\n2. Login\n");
        scanf("%d", &opcao1);
        while ((ch = getchar()) != '\n' && ch != EOF);

        switch(opcao1){
            case 1:
            printf("Escreva seu nome: ");
            fgets(nome, sizeof(nome), stdin);
            nome[strcspn(nome, "\n")] = '\0';

            printf("Escreva sua senha: ");
            fgets(senha, sizeof(senha), stdin);
            senha[strcspn(senha, "\n")] = '\0';


            sign_up(nome, senha);

            strcpy(nome, "???");
            strcpy(senha, "???");

            break;
            
            case 2:
            printf("Escreva seu nome: ");
            fgets(nome, sizeof(nome), stdin);
            nome[strcspn(nome, "\n")] = '\0';

            printf("Escreva sua senha: ");
            fgets(senha, sizeof(senha), stdin);
            senha[strcspn(senha, "\n")] = '\0';

            if (log_in(nome, senha)) {
                printf("\nLogin feito com sucesso!\n\n");
            } 
            else {
                printf("\nLogin falhado! Credenciais incorretas.\n");
                return 0;
            }
            registro = 0;
            processoCarregador = 1;
            break;
        }
    }

    while (processoCarregador == 1){ 

        interface(nome);

        printf("1 - Adicionar Informacao de Pagamento\n2 - Registro de Carros\n3 - Recarga\n4 - Finalizacao de Programa\n");
        scanf("%d", &opcao2);
        while ((ch = getchar()) != '\n' && ch != EOF);

        switch(opcao2){
        case 1: 

            pagamento(nome, senha);
            printf("Sua informacao agora esta registrada!\n");      
            break;
        case 2:

            carro(nome);
            break;

        case 3:
            recharge(nome); 
            break;

        case 4:
            printf("Obrigado por visitar o carregador GoodWe!");
            processoCarregador = 0;
            break;
        }        
    }
    return 0;
}  