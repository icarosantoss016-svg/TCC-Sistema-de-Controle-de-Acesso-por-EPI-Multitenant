from ultralytics import YOLO
import cv2
import requests
import time
import argparse

parser = argparse.ArgumentParser(description="Controle de EPIs SafeZone")
parser.add_argument('--fonte', type=int, default=0, help="Indice da camera fisica")
parser.add_argument('--setor', type=int, default=1, help="ID do setor")
parser.add_argument('--empresa', type=int, required=True, help="ID da empresa")
parser.add_argument('--url', type=str, default='https://tcc-sistema-de-controle-de-acesso-p-psi.vercel.app/api/acesso', help="URL da API de acesso")
args = parser.parse_args()

INDICE_CAMERA = args.fonte
ID_DO_SETOR = args.setor
ID_DA_EMPRESA = args.empresa
URL_DA_API = args.url

URL_BASE = URL_DA_API.split('/api/')[0]
URL_AGUARDAR = f"{URL_BASE}/api/aguardar-ativacao"

print("=" * 50)
print(" INICIANDO SENSOR DE EPI (GATILHO AUTOMATICO POR NFC)")
print(f" Empresa        : {ID_DA_EMPRESA}")
print(f" Setor          : {ID_DO_SETOR}")
print(f" Camera         : {INDICE_CAMERA}")
print(f" API Servidor   : {URL_DA_API}")
print("=" * 50)

modelo = YOLO('best.pt')
cap = cv2.VideoCapture(INDICE_CAMERA)

while True:
    print(f"\n[AGUARDANDO CARTAO] Aguardando leitura do cartao NFC para o setor {ID_DO_SETOR}...")

    try:
        resposta_espera = requests.get(f"{URL_AGUARDAR}?setor={ID_DO_SETOR}", timeout=30)
        if resposta_espera.status_code != 200 or not resposta_espera.json().get('ativar'):
            continue
    except requests.exceptions.Timeout:
        continue
    except requests.exceptions.RequestException:
        print("Aguardando conexao com o servidor...")
        time.sleep(2)
        continue

    print("Cartao identificado! Ativando camera e analisando imagem...")

    for _ in range(5):
        cap.read()

    ret, frame = cap.read()
    if not ret:
        print("Erro: Camera desconectada ou indisponivel.")
        break

    detecoes = modelo(frame, verbose=False, conf=0.75)[0]

    itens_na_tela = []
    for box in detecoes.boxes:
        id_classe = int(box.cls[0])
        nome = modelo.names[id_classe]
        itens_na_tela.append(nome.lower())

    pacote_dados = {
        "id_setor": ID_DO_SETOR,
        "id_empresa": ID_DA_EMPRESA,
        "itens_detectados": itens_na_tela
    }

    try:
        resposta = requests.post(URL_DA_API, json=pacote_dados, timeout=5)
        dados_resposta = resposta.json()

        print(f"[{time.strftime('%H:%M:%S')}] Localizados: {itens_na_tela} | Status do Acesso: {dados_resposta.get('acesso')}")

    except requests.exceptions.RequestException:
        print(f"[{time.strftime('%H:%M:%S')}] Erro ao comunicar com o servidor.")

cap.release()