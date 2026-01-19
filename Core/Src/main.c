/**
  ******************************************************************************
  * @file    Wifi/WiFi_HTTP_Server/src/main.c
  * @author  MCD Application Team
  * @brief   This file provides main program functions
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

#include <stdio.h>

#include <ai_datatypes_defines.h>
#include <ai_platform.h>
#include <network.h>
#include <network_data.h>

#ifdef __ICCARM__
#include <LowLevelIOInterface.h>
#endif

/* Private defines -----------------------------------------------------------*/
#define PORT           80

#define TERMINAL_USE


#define WIFI_WRITE_TIMEOUT 10000
#define WIFI_READ_TIMEOUT  10000
#define UDP_SOCKET           0
#define TCP_SOCKET				   1

#ifdef  TERMINAL_USE
#define LOG(a) printf a
#else
#define LOG(a)
#endif

#define SSID_SIZE     100
#define PASSWORD_SIZE 100
#define USER_CONF_MAGIC                 0x0123456789ABCDEFuLL

/* ---- MinMaxScaler constants (FROM COLAB) ---- */
#define WT_MIN    1.62f
#define WT_MAX   12.21f

#define EC_MIN    0.018f
#define EC_MAX    0.062f

#define PH_MIN    6.38f
#define PH_MAX    7.47f

#define TURB_MIN  0.0f
#define TURB_MAX 1471.4f

#define DO_MIN    5.63f
#define DO_MAX   14.91f

#define UDP_LOCAL_PORT  56830
#define TCP_LOCAL_PORT  56831

/* Private typedef------------------------------------------------------------*/

typedef struct {
  char ssid[SSID_SIZE];
  char password[PASSWORD_SIZE];
  uint8_t security;
} wifi_config_t;

typedef struct {
  uint64_t      wifi_config_magic;        /**< The USER_CONF_MAGIC magic word signals that the wifi config
                                               (wifi_config_t) is present in Flash. */
  wifi_config_t wifi_config;
} user_config_t;

typedef struct {
	char hostname[32];
	uint8_t ip[4];
	uint8_t node_nos;
} SensorNode_t;

typedef enum{
	MSG_POLL = 1,
	MSG_RESPONSE = 2
} msg_type_t;

typedef struct __attribute__((__packed__)){
	uint8_t msg_type;
} poll_packet_t;

typedef struct __attribute__((__packed__)){
	uint8_t msg_type;
	uint8_t node_id;
	int16_t value;
} sensor_response_packet_t;

typedef struct {
	int16_t temperature;
	int16_t pH;
	int16_t TDS;
	int16_t turbidity;
} sensors_data_t;

typedef enum {
	TEMP_NODE = 1,
	PH_NODE = 2,
	TDS_NODE = 3,
	TURBIDITY_NODE = 4,
} sensor_nodes_t;


/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
#if defined (TERMINAL_USE)
extern UART_HandleTypeDef hDiscoUart;
#endif /* TERMINAL_USE */

/* configuration storage in Flash memory */
#if defined(__ICCARM__)
/* IAR */
extern void __ICFEDIT_region_FIXED_LOC_start__;
const  user_config_t    *lUserConfigPtr = &__ICFEDIT_region_FIXED_LOC_start__;
#elif defined(__CC_ARM)
/* Keil / armcc */
user_config_t __uninited_region_start__ __attribute__((section("UNINIT_FIXED_LOC"), zero_init));
const  user_config_t    *lUserConfigPtr = &__uninited_region_start__;
#elif defined(__GNUC__)
/* GNU compiler */
user_config_t __uninited_region_start__ __attribute__((section("UNINIT_FIXED_LOC")));
const  user_config_t    *lUserConfigPtr = &__uninited_region_start__;
#endif

static volatile uint8_t button_flag = 0;
static user_config_t user_config;

//static  uint8_t http[1024];
static  uint8_t  IP_Addr[4];
//static  int     LedState = 0;

/* Private function prototypes -----------------------------------------------*/
#if defined (TERMINAL_USE)
#ifdef __GNUC__
/* With GCC, small printf (option LD Linker->Libraries->Small printf
   set to 'Yes') calls __io_putchar() */
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#define GETCHAR_PROTOTYPE int __io_getchar(void)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#define GETCHAR_PROTOTYPE int fgetc(FILE *f)
#endif /* __GNUC__ */
#endif /* TERMINAL_USE */

static void SystemClock_Config(void);
static WIFI_Status_t SendWebPage(uint8_t ledIsOn, uint8_t temperature);
static int wifi_server(void);
static int wifi_start(void);
static int wifi_connect(void);
static bool WebServerProcess(void);
static void Button_ISR(void);
static void Button_Reset(void);
static uint8_t Button_WaitForPush(uint32_t delay);

/* Private functions ---------------------------------------------------------*/
/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Configure LED2 */
//  BSP_LED_Init(LED2);

  /* USER push button is used to ask if reconfiguration is needed */
//  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* WIFI Web Server demonstration */
#if defined (TERMINAL_USE)
  /* Initialize all configured peripherals */
  hDiscoUart.Instance = DISCOVERY_COM1;
  hDiscoUart.Init.BaudRate = 115200;
  hDiscoUart.Init.WordLength = UART_WORDLENGTH_8B;
  hDiscoUart.Init.StopBits = UART_STOPBITS_1;
  hDiscoUart.Init.Parity = UART_PARITY_NONE;
  hDiscoUart.Init.Mode = UART_MODE_TX_RX;
  hDiscoUart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hDiscoUart.Init.OverSampling = UART_OVERSAMPLING_16;
  hDiscoUart.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hDiscoUart.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;


  BSP_COM_Init(COM1, &hDiscoUart);
  BSP_TSENSOR_Init();

  LOG(("\n****** AIoT based STP Controller Demonstration ******\n\n"));

#endif /* TERMINAL_USE */

  wifi_server();
}

/**
  * @brief  Send HTML page
  * @param  None
  * @retval None
  */


static int wifi_start(void)
{
  uint8_t  MAC_Addr[6];

 /*Initialize and use WIFI module */
  if(WIFI_Init() ==  WIFI_STATUS_OK)
  {
    printf("eS-WiFi Initialized.\n");
    if(WIFI_GetMAC_Address(MAC_Addr, sizeof(MAC_Addr)) == WIFI_STATUS_OK)
    {
      LOG(("eS-WiFi module MAC Address : %02X:%02X:%02X:%02X:%02X:%02X\n",
               MAC_Addr[0],
               MAC_Addr[1],
               MAC_Addr[2],
               MAC_Addr[3],
               MAC_Addr[4],
               MAC_Addr[5]));
    }
    else
    {
      LOG(("> ERROR : CANNOT get MAC address\n"));
      return -1;
    }
  }
  else
  {
    return -1;
  }
  return 0;
}



int wifi_connect(void)
{
  wifi_start();

//  memset(&user_config, 0, sizeof(user_config));
//  memcpy(&user_config, lUserConfigPtr, sizeof(user_config));
//  if (user_config.wifi_config_magic == USER_CONF_MAGIC)
//  {
    /* WiFi configuration is already in Flash. Ask if we want to change it */
//    printf("Already configured SSID: %s security: %d\n",
//           user_config.wifi_config.ssid, user_config.wifi_config.security);
//    printf("Press board User button (blue) within 5 seconds if you want to change the configuration.\n");
//    Button_Reset();
//    if (Button_WaitForPush(5000))
//    {
      /* we want to change the configuration already stored in Flash memory */
//      memset(&user_config, 0, sizeof(user_config));
//    }
//  }

//  if (user_config.wifi_config_magic != USER_CONF_MAGIC)
//  {
//    printf("\nEnter WiFi SSID : ");
//    gets(user_config.wifi_config.ssid);
//    LOG(("\nYou have entered %s as SSID.\n", user_config.wifi_config.ssid));

//    char c;
//    do
//    {
//        printf("\rEnter Security Mode (0 - Open, 1 - WEP, 2 - WPA, 3 - WPA2): ");
//        c = getchar();
//    }
//    while ( (c < '0')  || (c > '3'));
//    user_config.wifi_config.security = c - '0';
//    LOG(("\nYou have entered %d as the security mode.\n", user_config.wifi_config.security));

//    if (user_config.wifi_config.security != 0)
//    {
//      printf("\nEnter WiFi password : ");
//      gets(user_config.wifi_config.password);
//    }
//    user_config.wifi_config_magic = USER_CONF_MAGIC;
//    FLASH_Erase_Size((uint32_t)lUserConfigPtr, sizeof(user_config));
//    FLASH_Write((uint32_t)lUserConfigPtr, (uint32_t*)&user_config, sizeof(user_config));
//  }

  strcpy(user_config.wifi_config.ssid, "iQOO");
  user_config.wifi_config.security = 3; // For WPA2
  strcpy(user_config.wifi_config.password, "51835183");
  user_config.wifi_config_magic = USER_CONF_MAGIC;

  printf("\nConnecting to %s\n", user_config.wifi_config.ssid);
  WIFI_Ecn_t security;
  switch (user_config.wifi_config.security)
  {
    case 0:
      security = WIFI_ECN_OPEN;
      break;
    case 1:
      security = WIFI_ECN_WEP;
      break;
    case 2:
      security =  WIFI_ECN_WPA_PSK;
      break;
    case 3:
    default:
      security =  WIFI_ECN_WPA2_PSK;
      break;
  }
  if (WIFI_Connect(user_config.wifi_config.ssid, user_config.wifi_config.password, security) == WIFI_STATUS_OK)
  {
    if(WIFI_GetIP_Address(IP_Addr, sizeof(IP_Addr)) == WIFI_STATUS_OK)
    {
      LOG(("eS-WiFi module connected: got IP Address : %d.%d.%d.%d\n",
               IP_Addr[0],
               IP_Addr[1],
               IP_Addr[2],
               IP_Addr[3]));
    }
    else
    {
      LOG((" ERROR : es-wifi module CANNOT get IP address\n"));
      return -1;
    }
  }
  else
  {
     LOG(("ERROR : es-wifi module NOT connected\n"));
     return -1;
  }
  return 0;
}

int wifi_server(void)
{
	char buf[50];
	int buf_len = 0;
	ai_error ai_err;
	ai_i32 nbatch;
	uint32_t timestamp;
	float y_val;
	float y_do;

	// Chunk of memory used to hold intermediate values for neural network
	AI_ALIGNED(4) ai_u8 activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE];

	// Buffers used to store input and output tensors
	AI_ALIGNED(4) ai_i8 in_data[AI_NETWORK_IN_1_SIZE_BYTES];
	AI_ALIGNED(4) ai_i8 out_data[AI_NETWORK_OUT_1_SIZE_BYTES];

	// Pointer to our model
	ai_handle do_pred = AI_HANDLE_NULL;

	// Initialize wrapper structs that hold pointers to data and info about the
	// data (tensor height, width, channels)
	ai_buffer ai_input[AI_NETWORK_IN_NUM] = AI_NETWORK_IN;
	ai_buffer ai_output[AI_NETWORK_OUT_NUM] = AI_NETWORK_OUT;

	// Set working memory and get weights/biases from model
	ai_network_params ai_params = {
			AI_NETWORK_DATA_WEIGHTS(ai_network_data_weights_get()),
			AI_NETWORK_DATA_ACTIVATIONS(activations)
	};

	// Set pointers wrapper structs to our data buffers
	ai_input[0].n_batches = 1;
	ai_input[0].data = AI_HANDLE_PTR(in_data);
	ai_output[0].n_batches = 1;
	ai_output[0].data = AI_HANDLE_PTR(out_data);

  // Greetings!
  LOG(("\r\n\r\nSTM32 X-Cube-AI test\r\n"));

  // Create instance of neural network
  ai_err = ai_network_create(&do_pred, AI_NETWORK_DATA_CONFIG);
  if (ai_err.type != AI_ERROR_NONE)
  {
  	LOG(("Error: could not create NN instance\r\n"));
  	while(1);
  }

  // Initialize neural network
  if (!ai_network_init(do_pred, &ai_params))
  {
  	LOG(("Error: could not initialize NN\r\n"));
  	while(1);
  }
  //bool StopServer = false;

//  LOG(("\nRunning HTML Server test\n"));

  // connect to wifi network
  if (wifi_connect()!=0) return -1;
  
  // resolve IPs from hostnames
  SensorNode_t nodes[] = {
  		{"water-node.local", {0,0,0,0}, 2},
			{ "TDS.local", {0,0,0,0}, 1},
			{ "Temp.local", {0,0,0,0}, 1},
  };
  
  char Server_Hostname[] = "LAPTOP-KIE20SN4.local";
  uint8_t Server_IpAdd[4] = {0,0,0,0};
  uint16_t RemotePort = 3000;

  sensors_data_t data = {0};

  uint8_t tot_nodes = sizeof(nodes)/sizeof(nodes[0]);

  uint8_t dummyIP[4] = {0,0,0,0};

//  for(uint8_t it=0;it<tot_nodes;it++){
//  	if( WIFI_GetHostAddress(nodes[it].hostname,nodes[it].ip,4) == WIFI_STATUS_OK){
//  		LOG(("\nResolved %s to %d.%d.%d.%d",nodes[it].hostname,nodes[it].ip[0],nodes[it].ip[1],nodes[it].ip[2],nodes[it].ip[3]));
//  	}
//  	else{
//  		LOG(("\nFailed to resolve %s",nodes[it].hostname));
//  	}
//  }
  
//  if( WIFI_GetHostAddress(Server_Hostname,Server_IpAdd,4) == WIFI_STATUS_OK){
//    LOG(("\nResolved %s to %d.%d.%d.%d",Server_Hostname,Server_IpAdd[0],Server_IpAdd[1],Server_IpAdd[2],Server_IpAdd[3]));
//  }
//  else{
//    LOG(("\nFailed to resolve %s",Server_Hostname));
//  }

  // open sockets for UDP and TCP
  while (WIFI_OpenClientConnection(UDP_SOCKET, WIFI_UDP_PROTOCOL, "", dummyIP, 0, UDP_LOCAL_PORT) != WIFI_STATUS_OK){
      	LOG(("."));
  }
  LOG(("Successfully opened UDP socket"));
  
  while (WIFI_STATUS_OK != WIFI_OpenClientConnection(TCP_SOCKET, WIFI_TCP_PROTOCOL, "", Server_IpAdd, RemotePort, TCP_LOCAL_PORT)){
        LOG(("."));
  }
  LOG(("Successfully opened TCP socket"));
  
//  if (WIFI_STATUS_OK!=WIFI_StartServer(SOCKET, WIFI_TCP_PROTOCOL, 1, "", PORT))
//  {
//    LOG(("ERROR: Cannot start server.\n"));
//  }

//  LOG(("Server is running and waiting for an HTTP  Client connection to %d.%d.%d.%d\n",IP_Addr[0],IP_Addr[1],IP_Addr[2],IP_Addr[3]));

  do{

    // Poll sensor nodes for data
    for (uint8_t it=0; it<tot_nodes;it++){

		for (uint8_t node_nos = 0; node_nos < nodes[it].node_nos; node_nos++) {
			poll_packet_t poll_pkt;
			poll_pkt.msg_type = MSG_POLL; // Poll message

			uint8_t rx_buff[32];
			uint16_t sentLen = 0;
			uint16_t respLen = 0;

			if (WIFI_SendDataTo(UDP_SOCKET, (uint8_t *)&poll_pkt, sizeof(poll_pkt), &sentLen, WIFI_WRITE_TIMEOUT, nodes[it].ip, 3000) != WIFI_STATUS_OK || sentLen != sizeof(poll_pkt)){
				LOG(("\nFailed to send poll to %s",nodes[it].hostname));
			}
			else{
				LOG(("\nSent poll to %s",nodes[it].hostname));
			}

			if(WIFI_ReceiveData(UDP_SOCKET, (uint8_t *)rx_buff, sizeof(rx_buff), &respLen, WIFI_READ_TIMEOUT) != WIFI_STATUS_OK || respLen != sizeof(sensor_response_packet_t)){
				LOG(("\nFailed to receive response from %s",nodes[it].hostname));
			}
			else{
				sensor_response_packet_t resp;
				memcpy(&resp,rx_buff,sizeof(resp));

				if (resp.msg_type == MSG_RESPONSE){
					switch(resp.node_id){
						case TEMP_NODE:
							data.temperature = resp.value;
							LOG(("\nReceived temperature: %d",data.temperature));
							break;

						case PH_NODE:
							data.pH = resp.value;
							LOG(("\nReceived pH: %d",data.pH));
							break;

						case TDS_NODE:
							data.TDS = resp.value;
							LOG(("\nReceived TDS: %d",data.TDS));
							break;

						case TURBIDITY_NODE:
							data.turbidity = resp.value;
							LOG(("\nReceived turbidity: %d",data.turbidity));
							break;

						default:
							LOG(("\nReceived response with unknown node ID: %d",resp.node_id));
							break;
					}
				}
				else{
					LOG(("\nReceived invalid response from %s",nodes[it].hostname));
				}
			}
		}
    }

    // BOD inference
    ai_float *input = (ai_float *)in_data;

    /* Raw sensor values (example) */
    ai_float wt   = (ai_float)data.temperature * 0.01f;
    ai_float ec   = (ai_float)data.TDS * 0.01f;
    ai_float ph   = (ai_float)data.pH * 0.01f;
    ai_float turb = (ai_float)data.turbidity * 0.01f;

    /* MinMax scaling (IDENTICAL to sklearn) */
    input[0] = (wt   - WT_MIN)   / (WT_MAX   - WT_MIN);
    input[1] = (ec   - EC_MIN)   / (EC_MAX   - EC_MIN);
    input[2] = (ph   - PH_MIN)   / (PH_MAX   - PH_MIN);
    input[3] = (turb - TURB_MIN) / (TURB_MAX - TURB_MIN);

    // Perform inference
    nbatch = ai_network_run(do_pred, &ai_input[0], &ai_output[0]);
    if (nbatch != 1) {
    	LOG(("Error: could not run inference\r\n"));
    }

    // Read output (predicted y) of neural network
    y_val = ((float *)out_data)[0];

    /* Inverse MinMax scaling */
    y_do = y_val * (DO_MAX - DO_MIN) + DO_MIN;

    // Print output of neural network along with inference time (microseconds)
    LOG(("Output: %f \r\n",y_do));

    // Wait before doing it again
    HAL_Delay(500);

    // Data upload to backend server

    // Create JSON payload
    char json_payload[256];
    int json_len = snprintf(json_payload, sizeof(json_payload),
        "{"
        "\"temperature\":%d,"
        "\"ph\":%d,"
        "\"tds\":%d,"
        "\"turbidity\":%d"
    		"\"do\":%d"
        "}",
        data.temperature,
        data.pH,
        data.TDS,
        data.turbidity,
				y_do
    );

    if (json_len <= 0 || json_len >= sizeof(json_payload)) {
        LOG(("\nJSON creation failed"));
        continue;
    }

    /* ---------- Create HTTP POST request ---------- */

    char http_request[512];
    int http_len = snprintf(http_request, sizeof(http_request),
        "POST /api/v1/data HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %d\r\n"
        "Connection: keep-alive\r\n"
        "\r\n"
        "%s",
        Server_Hostname,
        json_len,
        json_payload
    );

    if (http_len <= 0 || http_len >= sizeof(http_request)) {
        LOG(("\nHTTP request creation failed"));
        continue;
    }

    /* ---------- Send HTTP request ---------- */

    uint16_t sentLen = 0;

    if (WIFI_SendData(
            TCP_SOCKET,
            (uint8_t *)http_request,
            http_len,
            &sentLen,
            WIFI_WRITE_TIMEOUT
        ) != WIFI_STATUS_OK || sentLen != http_len)
    {
        LOG(("\nHTTP POST failed"));
    }
    else {
        LOG(("\nHTTP POST sent successfully"));
    }

    uint8_t resp[256];
    uint16_t respLen = 0;

    if (WIFI_ReceiveData(TCP_SOCKET,
                         &resp,
                         sizeof(resp) - 1,
                         &respLen,
                         WIFI_READ_TIMEOUT) == WIFI_STATUS_OK
        && respLen > 0)
    {
        resp[respLen] = '\0';
        LOG(("\nHTTP response:\n%s", resp));
    }


    HAL_Delay(2000);


//
//    uint16_t sentLen = 0;
//    uint16_t respLen = 0;
//    static uint8_t resp[1024];
//
//    LOG(("Waiting connection to http://%d.%d.%d.%d\n",IP_Addr[0],IP_Addr[1],IP_Addr[2],IP_Addr[3]));
//    while (WIFI_STATUS_OK != WIFI_OpenClientConnection(SOCKET, WIFI_TCP_PROTOCOL, "STP1", BackendIP, RemotePort, 0))
//    {
//        LOG(("."));
//    }
//
//    LOG(("\nClient connected %d.%d.%d.%d:%d\n",BackendIP[0],BackendIP[1],BackendIP[2],BackendIP[3],RemotePort));

//    StopServer = WebServerProcess();

//    if (WIFI_CloseServerConnection(SOCKET) != WIFI_STATUS_OK)
//    {
//      LOG(("ERROR: failed to close current Server connection\n"));
//      return -1;
//    }

//    char req[1024];
//    char json[] = "{\"sensor\":\"temperature\",\"value\":69.5}";
//    char path[] = "/data";
//
//    int bodyLen = (int)strlen(json);
//    int reqLen = snprintf(req, sizeof(req),
//      "POST %s HTTP/1.1\r\n"
//      "Host: %d.%d.%d.%d\r\n"
//      "Content-Type: application/json\r\n"
//      "Content-Length: %d\r\n"
//      "Connection: close\r\n"
//      "\r\n"
//      "%s",
//      path, BackendIP[0], BackendIP[1], BackendIP[2], BackendIP[3], bodyLen, json);
//
//    if (reqLen < 0 || reqLen >= (int)sizeof(req))
//      goto cleanup;
//
//    /* Send request */
//    if (WIFI_SendData(SOCKET, (uint8_t *)req, (uint16_t)reqLen, &sentLen, WIFI_WRITE_TIMEOUT) != WIFI_STATUS_OK)
//      goto cleanup;
//
//    if (sentLen != (uint16_t)reqLen)
//      goto cleanup;
//
//    /* Read response (single read; loop if you expect larger/multiple chunks) */
//    if (WIFI_ReceiveData(SOCKET, resp, sizeof(resp), &respLen, WIFI_READ_TIMEOUT) == WIFI_STATUS_OK)
//    {
//      /* resp[0..respLen-1] contains HTTP response bytes */
//      /* Example: null-terminate and print a portion */
//      if (respLen < sizeof(resp))
//        resp[respLen] = '\0';
//      else
//        resp[sizeof(resp)-1] = '\0';
//
//      printf("HTTP response:\n%s\n", resp);
//    }
//
//    cleanup:
//    if (WIFI_CloseClientConnection(SOCKET) != WIFI_STATUS_OK)
//	{
//	  LOG(("ERROR: failed to close current Client connection\n"));
//	  return -1;
//	}
//    count++;
  }
  while(1);

  if (WIFI_CloseClientConnection(UDP_SOCKET) != WIFI_STATUS_OK)
  {
  	LOG(("ERROR: failed to close current Client connection\n"));
  }

  if (WIFI_CloseClientConnection(TCP_SOCKET) != WIFI_STATUS_OK)
  {
  	LOG(("ERROR: failed to close current Client connection\n"));
  }

//  if (WIFI_STATUS_OK!=WIFI_StopServer(UDP_SOCKET))
//  {
//    LOG(("ERROR: Cannot stop server.\n"));
//  }

  LOG(("Server is stop\n"));
  return 0;
}


//static bool WebServerProcess(void)
//{
//  uint8_t temp;
//  uint16_t  respLen;
//  static   uint8_t resp[1024];
//  bool    stopserver=false;
//
//  if (WIFI_STATUS_OK == WIFI_ReceiveData(UDP_SOCKET, resp, 1000, &respLen, WIFI_READ_TIMEOUT))
//  {
//   LOG(("get %d byte from server\n",respLen));
//
//   if( respLen > 0)
//   {
//      if(strstr((char *)resp, "GET")) /* GET: put web page */
//      {
//        temp = (int) BSP_TSENSOR_ReadTemp();
//        if(SendWebPage(LedState, temp) != WIFI_STATUS_OK)
//        {
//          LOG(("> ERROR : Cannot send web page\n"));
//        }
//        else
//        {
//          LOG(("Send page after  GET command\n"));
//        }
//       }
//       else if(strstr((char *)resp, "POST"))/* POST: received info */
//       {
//         LOG(("Post request\n"));
//
//         if(strstr((char *)resp, "radio"))
//         {
//           if(strstr((char *)resp, "radio=0"))
//           {
//             LedState = 0;
//             BSP_LED_Off(LED2);
//           }
//           else if(strstr((char *)resp, "radio=1"))
//           {
//             LedState = 1;
//             BSP_LED_On(LED2);
//           }
//           temp = (int) BSP_TSENSOR_ReadTemp();
//         }
//         if(strstr((char *)resp, "stop_server"))
//         {
//           if(strstr((char *)resp, "stop_server=0"))
//           {
//             stopserver = false;
//           }
//           else if(strstr((char *)resp, "stop_server=1"))
//           {
//             stopserver = true;
//           }
//         }
//         temp = (int) BSP_TSENSOR_ReadTemp();
//         if(SendWebPage(LedState, temp) != WIFI_STATUS_OK)
//         {
//           LOG(("> ERROR : Cannot send web page\n"));
//         }
//         else
//         {
//           LOG(("Send Page after POST command\n"));
//         }
//       }
//     }
//  }
//  else
//  {
//    LOG(("Client close connection\n"));
//  }
//  return stopserver;
//
// }

/**
  * @brief  Send HTML page
  * @param  None
  * @retval None
  */
//static WIFI_Status_t SendWebPage(uint8_t ledIsOn, uint8_t temperature)
//{
//  uint8_t  temp[50];
//  uint16_t SentDataLength;
//  WIFI_Status_t ret;
//
//  /* construct web page content */
//  strcpy((char *)http, (char *)"HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nPragma: no-cache\r\n\r\n");
//  strcat((char *)http, (char *)"<html>\r\n<body>\r\n");
//  strcat((char *)http, (char *)"<title>STM32 Web Server</title>\r\n");
//  strcat((char *)http, (char *)"<h2>STM32L4S Discovery kit IoT node : Web server using WiFi with STM32</h2>\r\n");
//  strcat((char *)http, (char *)"<br /><hr>\r\n");
//  strcat((char *)http, (char *)"<p><form method=\"POST\"><strong>Temp: <input type=\"text\" value=\"");
//  sprintf((char *)temp, "%d", temperature);
//  strcat((char *)http, (char *)temp);
//  strcat((char *)http, (char *)"\"> <sup>O</sup>C");
//
//  if (ledIsOn)
//  {
//    strcat((char *)http, (char *)"<p><input type=\"radio\" name=\"radio\" value=\"0\" >LED off");
//    strcat((char *)http, (char *)"<br><input type=\"radio\" name=\"radio\" value=\"1\" checked>LED on");
//  }
//  else
//  {
//    strcat((char *)http, (char *)"<p><input type=\"radio\" name=\"radio\" value=\"0\" checked>LED off");
//    strcat((char *)http, (char *)"<br><input type=\"radio\" name=\"radio\" value=\"1\" >LED on");
//  }
//
//  strcat((char *)http, (char *)"</strong><p><input type=\"submit\"></form></span>");
//  strcat((char *)http, (char *)"</body>\r\n</html>\r\n");
//
//  ret = WIFI_SendData(0, (uint8_t *)http, strlen((char *)http), &SentDataLength, WIFI_WRITE_TIMEOUT);
//
//  if((ret == WIFI_STATUS_OK) && (SentDataLength != strlen((char *)http)))
//  {
//    ret = WIFI_STATUS_ERROR;
//  }
//
//  return ret;
//}

/**
  * @brief  System Clock Configuration
  *         The system Clock is configured as follow :
  *            System Clock source            = PLL (MSI)
  *            SYSCLK(Hz)                     = 80000000
  *            HCLK(Hz)                       = 80000000
  *            AHB Prescaler                  = 1
  *            APB1 Prescaler                 = 1
  *            APB2 Prescaler                 = 1
  *            MSI Frequency(Hz)              = 4000000
  *            PLL_M                          = 1
  *            PLL_N                          = 40
  *            PLL_R                          = 2
  *            PLL_P                          = 7
  *            PLL_Q                          = 4
  *            Flash Latency(WS)              = 4
  * @param  None
  * @retval None
  */
static void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef RCC_ClkInitStruct;
  RCC_OscInitTypeDef RCC_OscInitStruct;

  /* MSI is enabled after System reset, activate PLL with MSI as source */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 40;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLP = 7;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }

  /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2
     clocks dividers */
  RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  if(HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    /* Initialization Error */
    while(1);
  }
}

/**
  * @brief Reset button state
  *        To be called before Button_WaitForPush()
  */
//void Button_Reset()
//{
//  button_flag = 0;
//}

/**
  * @brief Waiting for button to be pushed
  */
//uint8_t Button_WaitForPush(uint32_t delay)
//{
//  uint32_t time_out = HAL_GetTick() + delay;
//
//  do
//  {
//    if (button_flag > 0)
//    {
//      return button_flag;
//    }
//    HAL_Delay(100);
//  }
//  while (HAL_GetTick() < time_out);
//
//  return 0;
//}

#if defined (TERMINAL_USE)
/**
  * @brief  Retargets the C library printf function to the USART.
  * @param  None
  * @retval None
  */
PUTCHAR_PROTOTYPE
{
  /* Place your implementation of fputc here */
  /* e.g. write a character to the USART1 and Loop until the end of transmission */
  HAL_UART_Transmit(&hDiscoUart, (uint8_t *)&ch, 1, 0xFFFF);

  return ch;
}


#ifdef __ICCARM__
/**
  * @brief
  * @param
  * @retval
  */
size_t __read(int handle, unsigned char * buffer, size_t size)
{
  int nChars = 0;

  /* handle ? */

  for (/* Empty */; size > 0; --size)
  {
    uint8_t ch = 0;
    while (HAL_OK != HAL_UART_Receive(&hDiscoUart, (uint8_t *)&ch, 1, 30000))
    {
      ;
    }

    *buffer++ = ch;
    ++nChars;
  }

  return nChars;
}
#elif defined(__CC_ARM) || defined(__GNUC__)
/**
  * @brief  Retargets the C library scanf function to the USART.
  * @param  None
  * @retval None
  */
GETCHAR_PROTOTYPE
{
  /* Place your implementation of fgetc here */
  /* e.g. read a character on USART and loop until the end of read */
  uint8_t ch = 0;
  while (HAL_OK != HAL_UART_Receive(&hDiscoUart, (uint8_t *)&ch, 1, 30000))
  {
    ;
  }
  return ch;
}
#endif /* defined(__CC_ARM)  */
#endif /* TERMINAL_USE */

#ifdef USE_FULL_ASSERT

/**
   * @brief Reports the name of the source file and the source line number
   * where the assert_param error has occurred.
   * @param file: pointer to the source file name
   * @param line: assert_param error line source number
   * @retval None
   */
void assert_failed(uint8_t* file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
    ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */

}

#endif


/**
  * @brief  EXTI line detection callback.
  * @param  GPIO_Pin: Specifies the port pin connected to corresponding EXTI line.
  * @retval None
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  switch (GPIO_Pin)
  {
    case (USER_BUTTON_PIN):
    {
      Button_ISR();
      break;
    }
    case (GPIO_PIN_1):
    {
      SPI_WIFI_ISR();
      break;
    }
    default:
    {
      break;
    }
  }
}

/**
  * @brief  SPI3 line detection callback.
  * @param  None
  * @retval None
  */
void SPI3_IRQHandler(void)
{
  HAL_SPI_IRQHandler(&hspi);
}

/**
  * @brief Update button ISR status
  */
static void Button_ISR(void)
{
  button_flag++;
}


