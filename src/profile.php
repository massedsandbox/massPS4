<?php
// Offline profile; no PSN connection or credentials.
echo json_encode(['name'=>'massPS4','friends'=>[],'games'=>[],'trophies'=>0,'notifications'=>[]], JSON_THROW_ON_ERROR);
