document.addEventListener('DOMContentLoaded', () => {
    // Theme toggling
    const themeToggleBtn = document.getElementById('theme-toggle');
    const body = document.body;

    themeToggleBtn.addEventListener('click', () => {
        body.classList.toggle('light-theme');
        const icon = themeToggleBtn.querySelector('i');
        if (body.classList.contains('light-theme')) {
            icon.classList.remove('fa-moon');
            icon.classList.add('fa-sun');
        } else {
            icon.classList.remove('fa-sun');
            icon.classList.add('fa-moon');
        }
    });

    const runBtn = document.getElementById('run-btn');
    const spinner = document.getElementById('loading-spinner');
    
    // Add console output containers dynamically
    const cpuPanel = document.querySelector('.cpu-panel');
    const gpuPanel = document.querySelector('.gpu-panel');
    
    const cpuConsole = document.createElement('div');
    cpuConsole.className = 'console-output hidden';
    cpuPanel.appendChild(cpuConsole);
    
    const gpuConsole = document.createElement('div');
    gpuConsole.className = 'console-output hidden';
    gpuPanel.appendChild(gpuConsole);

    runBtn.addEventListener('click', async () => {
        const cpuCode = document.getElementById('cpu-code-input').value;
        const gpuCode = document.getElementById('gpu-code-input').value;

        if (!cpuCode || !gpuCode) {
            alert('Please enter both CPU and GPU code.');
            return;
        }

        runBtn.disabled = true;
        spinner.classList.remove('hidden');
        cpuConsole.classList.add('hidden');
        gpuConsole.classList.add('hidden');

        try {
            const response = await fetch('http://localhost:3000/api/run', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json'
                },
                body: JSON.stringify({ cpuCode, gpuCode })
            });

            const data = await response.json();
            
            if (response.ok) {
                updateMetrics(data);
                
                // Show console outputs
                cpuConsole.textContent = data.cpu.output || 'No output';
                cpuConsole.classList.remove('hidden');
                
                gpuConsole.textContent = data.gpu.output || 'No output';
                gpuConsole.classList.remove('hidden');
                
            } else {
                alert('Server error: ' + data.error);
            }
        } catch (error) {
            alert('Failed to connect to the server. Is server.js running?');
        } finally {
            runBtn.disabled = false;
            spinner.classList.add('hidden');
        }
    });

    function updateMetrics(data) {
        // CPU Metrics
        const cpuTime = data.cpu.success ? data.cpu.time.toFixed(2) : 0;
        document.getElementById('cpu-usage').innerText = cpuTime; // Reusing usage field for Time MS for now
        document.getElementById('cpu-usage-bar').style.width = data.cpu.success ? '100%' : '0%';
        
        // GPU Metrics
        const gpuTime = data.gpu.success ? data.gpu.time.toFixed(2) : 0;
        document.getElementById('gpu-usage').innerText = gpuTime; // Reusing usage field for Time MS for now
        document.getElementById('gpu-usage-bar').style.width = data.gpu.success ? '100%' : '0%';

        updateCharts(data.cpu.success ? 100 : 0, data.gpu.success ? 100 : 0);
    }

    function updateCharts(newCpu, newGpu) {
        const cpuBars = document.querySelectorAll('.cpu-chart .bar');
        const gpuBars = document.querySelectorAll('.gpu-chart .bar');
        
        // Shift CPU bars
        for (let i = 0; i < cpuBars.length - 1; i++) {
            cpuBars[i].style.height = cpuBars[i+1].style.height;
        }
        cpuBars[cpuBars.length - 1].style.height = `${newCpu}%`;

        // Shift GPU bars
        for (let i = 0; i < gpuBars.length - 1; i++) {
            gpuBars[i].style.height = gpuBars[i+1].style.height;
        }
        gpuBars[gpuBars.length - 1].style.height = `${newGpu}%`;
    }
});
