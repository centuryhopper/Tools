import requests

url = "https://api.open-meteo.com/v1/forecast"
params = {
    "latitude": 39.0521,
    "longitude": -77.2432,
    "daily": ["temperature_2m_max", "temperature_2m_min"],
    "temperature_unit": "fahrenheit",
    "timezone": "America/New_York",
    "forecast_days": 2,
}

response = requests.get(url, params=params, timeout=10)
response.raise_for_status()
daily = response.json()["daily"]

# Index 0 is today; index 1 is tomorrow
tomorrow_date = daily["time"][1]
high_temp = daily["temperature_2m_max"][1]
low_temp = daily["temperature_2m_min"][1]

print(f"Forecast for {tomorrow_date} (Travilah, MD):")
print(
    f"High: {high_temp}°F | Low: {low_temp}°F %s" % "(stay warm!)"
    if low_temp < 50
    else ""
)
