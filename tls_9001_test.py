import ssl
import paho.mqtt.client as mqtt
import time

RESULT = {
    0: "Connection accepted",
    5: "Not authorised",
    4: "Bad user name or password",
    "other": "see code",
}

received = []


def build_client(cid):
    client = mqtt.Client(
        callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
        client_id=cid,
        transport="websockets",
    )
    client.tls_set(
        ca_certs="mosquitto/certs/ca.crt",
        certfile="mosquitto/certs/browser.crt",
        keyfile="mosquitto/certs/browser.key",
        tls_version=ssl.PROTOCOL_TLS_CLIENT,
    )
    return client


def run(cid, username, password):
    client = build_client(cid)

    def on_connect(cl, userdata, flags, reason_code, properties=None):
        code = reason_code.value if hasattr(reason_code, "value") else reason_code
        print(f"[{cid}] CONNECT result={code} -> {RESULT.get(code, 'unknown')}")

    def on_message(cl, userdata, msg):
        received.append(msg.topic)
        print(f"[{cid}] msg {msg.topic} -> {msg.payload.decode()}")

    def on_disconnect(cl, userdata, flags, reason_code, properties=None):
        print(f"[{cid}] DISCONNECT rc={reason_code}")

    client.on_connect = on_connect
    client.on_message = on_message
    client.on_disconnect = on_disconnect

    try:
        client.username_pw_set(username, password)
    except Exception:
        pass

    try:
        client.connect("localhost", 9001, 30)
    except Exception as e:
        print(f"[{cid}] FAILED to connect: {type(e).__name__}: {e}")
        return

    client.loop_start()
    client.subscribe("usine/#", qos=0)
    time.sleep(6)
    client.disconnect()
    client.loop_stop()


print("=== Test 1: browser cert CN, login telegraf/telegraf_password ===")
run("web-test-1", "telegraf", "telegraf_password")
print(f"   messages received: {len(received)}")