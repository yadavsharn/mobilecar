from flask import Flask, request
import os
from datetime import datetime

app = Flask(__name__)

UPLOAD_FOLDER = 'uploads'
os.makedirs(UPLOAD_FOLDER, exist_ok=True)

@app.route('/upload', methods=['POST'])
def upload_data():
    try:
        speed = request.form.get('speed')
        location = request.form.get('location')
        organ_life = request.form.get('organ_life')
        image = request.files.get('image')

        print("🚗 Car Speed:", speed)
        print("📍 Location:", location)
        print("🫀 Organ Life:", organ_life)

        if image:
            filename = datetime.now().strftime('%Y%m%d_%H%M%S') + "_photo.jpg"
            filepath = os.path.join(UPLOAD_FOLDER, filename)
            image.save(filepath)
            print(f"🖼️  Image saved at: {filepath}")
        else:
            print("⚠️  No image received.")

        return {"status": "success", "message": "Data received"}, 200

    except Exception as e:
        print("❌ Error:", e)
        return {"status": "error", "message": str(e)}, 500

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000)
