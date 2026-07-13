const express = require('express');
const cors = require('cors');
const fs = require('fs');
const { exec } = require('child_process');
const path = require('path');
const util = require('util');
const execPromise = util.promisify(exec);

const app = express();
const port = 3000;

app.use(cors());
app.use(express.json());
app.use(express.static(path.join(__dirname)));

app.post('/api/run', async (req, res) => {
    const { cpuCode, gpuCode } = req.body;
    
    if (!cpuCode || !gpuCode) {
        return res.status(400).json({ error: 'Both CPU and GPU code are required.' });
    }

    const cpuFileName = 'temp_user_cpu.c';
    const gpuFileName = 'temp_user_gpu.cu';
    const cpuExecutable = './temp_user_cpu.exe';
    const gpuExecutable = './temp_user_gpu.exe';

    try {
        // Write the code to files
        fs.writeFileSync(cpuFileName, cpuCode);
        fs.writeFileSync(gpuFileName, gpuCode);

        const results = {
            cpu: { success: false, output: '', time: 0 },
            gpu: { success: false, output: '', time: 0 }
        };

        // Compile and Run CPU Code
        try {
            await execPromise(`gcc ${cpuFileName} -o ${cpuExecutable}`);
            const startCpu = process.hrtime.bigint();
            const { stdout: cpuOut } = await execPromise(cpuExecutable);
            const endCpu = process.hrtime.bigint();
            
            results.cpu.success = true;
            results.cpu.output = cpuOut;
            results.cpu.time = Number(endCpu - startCpu) / 1000000; // milliseconds
        } catch (error) {
            results.cpu.output = error.message;
        }

        // Compile and Run GPU Code
        try {
            await execPromise(`nvcc ${gpuFileName} -o ${gpuExecutable}`);
            const startGpu = process.hrtime.bigint();
            const { stdout: gpuOut } = await execPromise(gpuExecutable);
            const endGpu = process.hrtime.bigint();
            
            results.gpu.success = true;
            results.gpu.output = gpuOut;
            results.gpu.time = Number(endGpu - startGpu) / 1000000; // milliseconds
        } catch (error) {
            results.gpu.output = error.message;
        }

        res.json(results);

    } catch (error) {
        res.status(500).json({ error: 'Failed to process request: ' + error.message });
    } finally {
        // Cleanup temp files
        const filesToClean = [cpuFileName, gpuFileName, 'temp_user_cpu.exe', 'temp_user_gpu.exe', 'temp_user_gpu.lib', 'temp_user_gpu.exp'];
        filesToClean.forEach(file => {
            if (fs.existsSync(file)) {
                try { fs.unlinkSync(file); } catch (e) { console.error('Failed to delete', file, e); }
            }
        });
    }
});

app.listen(port, () => {
    console.log(`Server listening at http://localhost:${port}`);
});
