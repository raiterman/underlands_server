"""New password for the admin panel:  python3 tools/admin_password.py
Writes the password to admin-password.txt (never committed) and prints the ADMIN_HASH value for the server."""
import hashlib, os, secrets
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'admin-password.txt')
password, salt = secrets.token_urlsafe(24), secrets.token_hex(16)
with os.fdopen(os.open(R, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), 'w') as f: f.write(password+'\n')
print(salt+':'+hashlib.pbkdf2_hmac('sha256', password.encode(), salt.encode(), 4000).hex())
