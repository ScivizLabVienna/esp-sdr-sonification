#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>
#include "spectrum.h"
#include "capture.h"
#define SERVICE BT_UUID_128_ENCODE(0xa6c00001,0x9a7e,0x44e1,0xa217,0xfd9c46b32f12)
#define CHARAC BT_UUID_128_ENCODE(0xa6c00002,0x9a7e,0x44e1,0xa217,0xfd9c46b32f12)
/* Do not enable until board-specific RF ownership and restoration are verified. */
#ifndef LIVE_CAPTURE
#define LIVE_CAPTURE 0
#endif
static atomic_t subscribed,connected,advertise=ATOMIC_INIT(1);
static float i[FFT_N],q[FFT_N];
static void ccc(const struct bt_gatt_attr *attr,uint16_t value){(void)attr;atomic_set(&subscribed,value==BT_GATT_CCC_NOTIFY);}
BT_GATT_SERVICE_DEFINE(sdr_service,
 BT_GATT_PRIMARY_SERVICE(BT_UUID_DECLARE_128(SERVICE)),
 BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_128(CHARAC),BT_GATT_CHRC_NOTIFY,0,NULL,NULL,NULL),
 BT_GATT_CCC(ccc,BT_GATT_PERM_READ|BT_GATT_PERM_WRITE));
static const struct bt_data ad[]={BT_DATA_BYTES(BT_DATA_FLAGS,BT_LE_AD_GENERAL|BT_LE_AD_NO_BREDR),BT_DATA_BYTES(BT_DATA_UUID128_ALL,SERVICE)};
static const struct bt_data sd[]={BT_DATA(BT_DATA_NAME_COMPLETE,CONFIG_BT_DEVICE_NAME,sizeof(CONFIG_BT_DEVICE_NAME)-1)};
static void on_connect(struct bt_conn *c,uint8_t err){(void)c;atomic_set(&connected,!err);if(err)atomic_set(&advertise,1);printk("connect err=%u\n",err);}
static void on_disconnect(struct bt_conn *c,uint8_t reason){(void)c;atomic_clear(&connected);atomic_clear(&subscribed);atomic_set(&advertise,1);printk("disconnect reason=%u\n",reason);}
BT_CONN_CB_DEFINE(callbacks)={.connected=on_connect,.disconnected=on_disconnect};
int main(void){
 uint8_t seq=0,levels[BANDS],msg[CHUNK];unsigned frames=0,ok=0,errors=0,skips=0;int64_t report=k_uptime_get();
 spectrum_init();int err=bt_enable(NULL);if(err){printk("BLE init failed %d\n",err);return 0;}
 printk("SDR sonification mode=%s\n",LIVE_CAPTURE?"LIVE EXPERIMENT":"SYNTHETIC I/Q");
 while(1){int64_t start=k_uptime_get();
  if(atomic_cas(&advertise,1,0)&&!atomic_get(&connected)){err=bt_le_adv_start(BT_LE_ADV_CONN_FAST_1,ad,ARRAY_SIZE(ad),sd,ARRAY_SIZE(sd));if(err){printk("adv error %d\n",err);atomic_set(&advertise,1);k_sleep(K_MSEC(250));continue;}}
  if(atomic_get(&connected)&&atomic_get(&subscribed)){
   if(LIVE_CAPTURE){err=capture_snapshot(i,q);if(err){skips++;if(skips==1)printk("capture unavailable %d; no live frames\n",err);goto sleep;}}else synth_iq(frames,i,q);
   spectrum(i,q,levels);frames++;int sent=0;
   for(uint8_t p=0;p<4;p++){packet(msg,levels,seq,p,LIVE_CAPTURE);err=bt_gatt_notify(NULL,&sdr_service.attrs[2],msg,sizeof(msg));if(err){errors++;break;}sent++;}
   seq++;if(sent==4)ok++;
  }
 sleep:
  if(k_uptime_get()-report>=5000){printk("frames=%u queued=%u notify_errors=%u capture_skips=%u\n",frames,ok,errors,skips);report=k_uptime_get();}
  int64_t remain=50-(k_uptime_get()-start);k_sleep(K_MSEC(remain>0?remain:1));
 }
}
