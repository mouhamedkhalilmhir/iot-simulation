import ssl                                   # ssl module gives us the exception type for TLS failures
import certifi                               # certifi = Mozilla's bundle of public CAs, shipped as a file
import paho.mqtt.client as mqtt              # paho = Python MQTT client library

# Create the MQTT client (not connected yet, just an object)
client = mqtt.Client(
    callback_api_version=mqtt.CallbackAPIVersion.VERSION2,  # paho 2.x requires declaring the callback API version
    client_id="untrusted-spy",               # an identity we invent for this connection
    transport="websockets",                  # port 9001 speaks WebSocket, NOT raw MQTT → must tell paho
)

# Turn on TLS for this connection.
# ca_certs=certifi.where()  →  "ignore the Windows trust store,
# use ONLY the Mozilla public CA list (a file on disk)."
# Our private CA is NOT in that list → the broker's cert will fail verification.
client.tls_set(ca_certs=certifi.where())

# connect() performs the TCP connection AND the TLS handshake right here.
# If the broker's certificate can't be verified, this raises
# ssl.SSLCertVerificationError immediately (before any MQTT is sent).
try:
    client.connect("localhost", 9001, 60)    # host, port, keepalive-seconds
    # This line only runs if TLS verification PASSED (bad in our demo)
    print("CONNECTED — that's bad, we shouldn't be trusted!")
except ssl.SSLCertVerificationError as e:    # catch ONLY the certificate-verification failure
    # This line only runs if the cert was rejected (good — that's the point)
    print("Locked out as expected:")
    print(e)