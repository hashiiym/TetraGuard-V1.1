#pragma once
// Copy to Secrets.h (ignored by Git), never commit real credentials.
constexpr char WIFI_SSID[]="";
constexpr char WIFI_PASSWORD[]="";
constexpr char BOT_TOKEN[]="";
constexpr char CHAT_ID[]="";
// Obtain current trusted CA certificate(s) for api.telegram.org from a verified source.
// Use PEM root CA(s), not a server leaf certificate. Empty = refuse to send.
constexpr char TELEGRAM_CA[]="";
