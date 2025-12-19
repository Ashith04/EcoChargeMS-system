try {
    Write-Host "Starting EcoSystem Server..."
    Write-Host "Server should be running on http://localhost:8080"
    Write-Host "Press Ctrl+C to stop the server"
    Write-Host ""
    
    & ".\eco_server.exe"
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Server exited with code: $LASTEXITCODE" -ForegroundColor Red
        Write-Host "Error: The server failed to start. This could be due to:" -ForegroundColor Yellow
        Write-Host "  1. Missing runtime dependencies" -ForegroundColor Yellow
        Write-Host "  2. Corrupted executable" -ForegroundColor Yellow
        Write-Host "  3. Permission issues" -ForegroundColor Yellow
    }
} catch {
    Write-Host "Exception occurred: $_" -ForegroundColor Red
}

Read-Host "Press Enter to exit"
