import {mkdir,stat,rename,rm} from 'node:fs/promises';
import {spawnSync} from 'node:child_process';
await mkdir(new URL('./models/',import.meta.url),{recursive:true});
const models={ 'pose.task':'https://storage.googleapis.com/mediapipe-models/pose_landmarker/pose_landmarker_lite/float16/1/pose_landmarker_lite.task', 'objects.tflite':'https://storage.googleapis.com/mediapipe-models/object_detector/efficientdet_lite0/float32/1/efficientdet_lite0.tflite' };
for(const [name,url] of Object.entries(models)){
 const path=new URL('models/'+name,import.meta.url).pathname;const tmp=path+'.part';
 try{if((await stat(path)).size>100000){console.log(name+' already downloaded');continue;}}catch{}
 console.log('Downloading '+name+' ...');const r=spawnSync('curl',['-fL','--retry','2','--connect-timeout','20','-o',tmp,url],{stdio:'inherit'});if(r.status!==0){await rm(tmp,{force:true});throw Error('Download failed. Connect to internet and rerun npm run setup.');}if((await stat(tmp)).size<100000)throw Error('Unexpected small model file');await rename(tmp,path);
}
console.log('AI MODELS READY. You can now switch to ECHO-VISION Wi-Fi.');
