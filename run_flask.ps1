$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location -LiteralPath $projectRoot

python -c "import flask" 2>$null
if ($LASTEXITCODE -ne 0) {
    throw "Flask is missing. Install it with: python -m pip install -r requirements.txt"
}

Write-Host "Starting Smart Parking at http://127.0.0.1:5000"
python app.py
