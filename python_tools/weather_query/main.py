import requests
import os


def notify_email(subject: str, msg: str = "Done") -> None:
    key = os.environ.get("RESEND_API_KEY")
    if not key:
        print("notify_email: RESEND_API_KEY not set")
        return
    try:
        r = requests.post(
            "https://api.resend.com/emails",
            headers={"Authorization": f"Bearer {key}"},
            json={
                "from": "Alerts <alerts@leoums.dev>",
                "to": ["lynnfavor7@gmail.com"],
                "subject": subject,
                "text": msg,
            },
            timeout=10,
        )
        r.raise_for_status()
    except requests.RequestException as e:
        print(f"notify_email: failed: {e}")


url = "https://api.open-meteo.com/v1/forecast"
params = {
    "latitude": 28.513981,
    "longitude": -81.458221,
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

result = f"Forecast for {tomorrow_date} (Metrowest, FL): "
suffix = " (stay warm!)" if low_temp < 50 else ""
result += suffix
result += f"High: {high_temp}°F | Low: {low_temp}°F{suffix}"
print(result)

notify_email("Weather forecast for tomorrow", result)
