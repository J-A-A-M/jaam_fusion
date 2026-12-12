// Theme helpers
function detectSystemTheme() {
    return (window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches) ? 'dark' : 'light';
}

function getThemeFromCookie() {
    const cookies = document.cookie.split(';');
    for (let cookie of cookies) {
        const [name, value] = cookie.trim().split('=');
        if (name === 'jaam_theme') return value;
    }
    return null;
}

function setThemeCookie(theme) {
    document.cookie = 'jaam_theme=' + theme + '; max-age=31536000; path=/';
}

function applyTheme(theme, persist = true) {
    document.documentElement.setAttribute('data-theme', theme);
    if (persist) {
        setThemeCookie(theme);
    }
}

function toggleTheme() {
    const currentTheme = document.documentElement.getAttribute('data-theme') || 'light';
    const newTheme = currentTheme === 'dark' ? 'light' : 'dark';
    applyTheme(newTheme, true);
}

function initTheme() {
    const savedTheme = getThemeFromCookie();
    const theme = savedTheme || detectSystemTheme();
    applyTheme(theme, !!savedTheme);
    if (!savedTheme && window.matchMedia) {
        const mediaQuery = window.matchMedia('(prefers-color-scheme: dark)');
        mediaQuery.addListener(function(e) {
            if (!getThemeFromCookie()) {
                applyTheme(e.matches ? 'dark' : 'light', false);
            }
        });
    }
}

document.addEventListener('DOMContentLoaded', initTheme);

// System UI helpers
function getMemoryColor(percent) {
    if (percent < 50) return '#28a745';
    if (percent < 75) return '#ffc107';
    return '#dc3545';
}

function formatDuration(seconds) {
    seconds = Math.max(0, Math.floor(seconds || 0));
    
    const days = Math.floor(seconds / 86400); // 86400 seconds in a day
    const remainingAfterDays = seconds % 86400;
    const h = Math.floor(remainingAfterDays / 3600);
    const m = Math.floor((remainingAfterDays % 3600) / 60);
    
    if (days > 0) {
        return days + 'д ' + h + 'г ' + m + 'хв';
    } else {
        return h + 'г ' + m + 'хв';
    }
}

function createMetricContainer() {
    const div = document.createElement('div');
    div.className = 'system-metric';
    return div;
}

function svgNode(svgStr) {
    const span = document.createElement('span');
    span.innerHTML = svgStr;
    const svg = span.firstElementChild;
    return svg ? svg : document.createTextNode('');
}

function addMetric(panel, iconSvg, labelText, valueEl) {
    const wrap = createMetricContainer();
    const icon = svgNode(iconSvg || '');
    if (icon.nodeType !== 3) {
        icon.classList.add('metric-icon');
    }
    
    const lab = document.createElement('span');
    lab.className = 'metric-label';
    lab.textContent = labelText + ':';
    
    const val = document.createElement('span');
    val.className = 'metric-value';
    if (valueEl instanceof HTMLElement) {
        val.appendChild(valueEl);
    } else {
        val.textContent = valueEl;
    }
    
    wrap.appendChild(icon);
    wrap.appendChild(lab);
    wrap.appendChild(val);
    panel.appendChild(wrap);
    return wrap;
}

function renderSystemPanelFromSchema(data) {
    const panel = document.getElementById('systemPanel');
    if (!panel) return;
    
    panel.innerHTML = '';
    const items = (data && data.system) ? data.system : [];
    
    for (const item of items) {
        const type = item[0];
        
        if (type === 'text') {
            const label = item[2];
            const iconSvg = item[3];
            const value = item[4];
            const text = (value !== null && value !== undefined) ? value : '--';
            addMetric(panel, iconSvg, label, text);
            
        } else if (type === 'bar') {
            const label = item[2];
            const unit = item[3];
            const iconSvg = item[4];
            const used = item[5];
            const total = item[6];
            const percent = total > 0 ? Math.min(100, Math.max(0, (used / total) * 100)) : 0;
            
            const value = document.createElement('span');
            value.textContent = used + '/' + total + ' ' + unit;
            
            const metric = addMetric(panel, iconSvg, label, value);
            
            const bar = document.createElement('div');
            bar.className = 'memory-bar';
            const fill = document.createElement('div');
            fill.className = 'memory-fill';
            fill.style.width = percent + '%';
            fill.style.backgroundColor = getMemoryColor(percent);
            bar.appendChild(fill);
            metric.appendChild(bar);
            
        } else if (type === 'number') {
            const label = item[2];
            const unit = item[3];
            const iconSvg = item[4];
            const value = item[5];
            const text = (value !== null && value !== undefined) ? 
                        (value + (unit ? (' ' + unit) : '')) : '--';
            addMetric(panel, iconSvg, label, text);
            
        } else if (type === 'time') {
            const label = item[2];
            const iconSvg = item[3];
            const seconds = item[4];
            addMetric(panel, iconSvg, label, formatDuration(seconds));
        }
    }
}

function updateSystemInfo() {
    // Only fetch if system panel is visible
    if (!systemPanelVisible) return;
    
    fetch('/system-info')
        .then(r => r.json())
        .then(data => {
            if (data && Array.isArray(data.system) && data.system.length) {
                renderSystemPanelFromSchema(data);
            } else {
                const panel = document.getElementById('systemPanel');
                if (panel) {
                    panel.innerHTML = '<span class="system-no-data">Системна інформація недоступна</span>';
                }
            }
        })
        .catch(err => console.error('Error fetching system info:', err));
}

// Alerts panel
function updateAlertsInfo() {
    // Only fetch if alerts panel is visible
    if (!alertsPanelVisible) return;
    
    fetch('/alerts-info')
        .then(r => r.json())
        .then(data => {
            const alertsContent = document.getElementById('alertsContent');
            if (!alertsContent) return;
            
            if (!data.regions || data.regions.length === 0) {
                alertsContent.innerHTML = '<span class="alerts-no-alerts">Немає активних тривог</span>';
                const adp = document.getElementById('alertsDetailsPanel');
                if (adp) adp.innerHTML = '';
                return;
            }
            
            let activeRegions = data.regions.length;
            let totalAlerts = 0;
            data.regions.forEach(region => {
                if (region.alerts && typeof region.alerts === 'object') {
                    Object.values(region.alerts).forEach(alert => {
                        if (alert) totalAlerts++;
                    });
                }
            });
            
            alertsContent.innerHTML = '<span class="alerts-error">' + 
                                    activeRegions + ' регіонів (' + totalAlerts + ' тривог)</span>';
            
            const alertsDetailsPanel = document.getElementById('alertsDetailsPanel');
            if (!alertsDetailsPanel) return;
            
            const alertTypes = [
                {key: 'air', label: 'Повітряна тривога (високий рівень)',
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 38 38" fill="none"><defs><clipPath id="clip0_1253_836"><rect width="24" height="24" fill="white" transform="translate(7 7)"/></clipPath></defs><circle cx="19" cy="19" r="19" fill="#D55B50"/><g clip-path="url(#clip0_1253_836)"><path fill-rule="evenodd" clip-rule="evenodd" d="M23.1813 12.3365L23.4098 8.798L24.6992 7.50708L25.8692 9.64465L23.1813 12.3365ZM10.161 23.9349C10.1088 23.9926 10.0586 24.0535 10.0106 24.1177C8.82995 25.6952 8.22721 27.0553 7.92452 28.0985C7.54354 29.4114 8.58945 30.4574 9.90208 30.0752C10.9451 29.7716 12.3049 29.167 13.8817 27.9826C13.9451 27.9349 14.0055 27.8851 14.0627 27.8333C14.69 27.3603 15.3494 26.7923 16.0747 26.0659L11.935 21.9264C11.2079 22.6546 10.6339 23.3054 10.161 23.9349ZM29.2034 14.5938L25.6678 14.8229L28.356 12.1295L30.4931 13.3026L29.2034 14.5938ZM19.9385 13.9233L12.4869 21.3745L16.6267 25.514L24.0782 18.0629L19.9385 13.9233ZM23.249 12.9607C23.2588 12.9496 23.269 12.9387 23.2796 12.9281L26.3258 9.8821C26.6087 9.5992 27.0674 9.5992 27.3503 9.8821L28.1197 10.6514C28.4026 10.9343 28.4026 11.393 28.1197 11.6759L25.0735 14.7219C25.0629 14.7325 25.052 14.7427 25.041 14.7525C25.514 15.6383 25.3771 16.7641 24.6302 17.5109L20.4904 13.3714C21.2373 12.6246 22.3632 12.4877 23.249 12.9607Z" fill="#141921"/></g></svg>'},
                {key: 'air_low', label: 'Повітряна тривога (низький рівень)',
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 38 38" fill="none"><defs><clipPath id="clip0_air_low"><rect width="24" height="24" fill="white" transform="translate(7 7)"/></clipPath></defs><circle cx="19" cy="19" r="19" fill="#E6CD40"/><g clip-path="url(#clip0_air_low)"><path fill-rule="evenodd" clip-rule="evenodd" d="M23.1813 12.3365L23.4098 8.798L24.6992 7.50708L25.8692 9.64465L23.1813 12.3365ZM10.161 23.9349C8.82995 25.6952 8.22721 27.0553 7.92452 28.0985C7.54354 29.4114 8.58945 30.4574 9.90208 30.0752C10.9451 29.7716 12.3049 29.167 13.8817 27.9826C14.69 27.3603 15.3494 26.7923 16.0747 26.0659L11.935 21.9264C11.2079 22.6546 10.6339 23.3054 10.161 23.9349ZM29.2034 14.5938L25.6678 14.8229L28.356 12.1295L30.4931 13.3026L29.2034 14.5938ZM19.9385 13.9233L12.4869 21.3745L16.6267 25.514L24.0782 18.0629L19.9385 13.9233Z" fill="#141921"/></g></svg>'},
                {key: 'artillery', label: 'Артобстріл', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 38 38" fill="none"><circle cx="19" cy="19" r="19" fill="#FF9900"/><g clip-path="url(#clip0_1253_7001)"><path fill-rule="evenodd" clip-rule="evenodd" d="M25.0462 12.2486L25.474 10.1808L27.4499 7.67603L30.3242 9.94179L28.3486 12.4468L26.4368 13.3448C26.3353 13.3925 26.2463 13.463 26.1769 13.551L22.2811 18.4896L21.0101 17.4876L24.9061 12.549C24.9753 12.461 25.0234 12.358 25.0461 12.2483L25.0462 12.2486ZM24.8029 30.3239C26.6678 30.3239 28.1799 28.8123 28.1799 26.9481C28.1799 25.0838 26.6678 23.5722 24.8029 23.5722C22.938 23.5722 21.4258 25.0838 21.4258 26.9481C21.4258 28.8123 22.938 30.3239 24.8029 30.3239ZM24.8028 28.2502C25.5222 28.2502 26.1054 27.6671 26.1054 26.948C26.1054 26.229 25.5222 25.6459 24.8028 25.6459C24.0835 25.6459 23.5003 26.229 23.5003 26.948C23.5003 27.6671 24.0835 28.2502 24.8028 28.2502ZM18.6621 17.31L17.1939 19.1711L16.0821 18.2947L15.4273 18.3721L9.9556 25.3084H8.35168C7.97866 25.3084 7.67627 25.6107 7.67627 25.9836V28.8772C7.67627 29.25 7.97866 29.5523 8.35168 29.5523H8.63925L8.04223 30.1482C7.98138 30.209 8.02441 30.3129 8.11041 30.3129H10.6289C10.6544 30.3129 10.6789 30.3028 10.697 30.2847L11.431 29.5523L21.0572 29.5523C20.4738 28.8442 20.1233 27.937 20.1233 26.9481C20.1233 26.3651 20.2451 25.8106 20.4646 25.3084H18.5939L22.5104 20.3436L22.433 19.6891L19.3168 17.2326L18.6621 17.31Z" fill="#141921"/></g><defs><clipPath id="clip0_1253_7001"><rect width="24" height="24" fill="white" transform="translate(7 7)"/></clipPath></defs></svg>'},
                {key: 'urban', label: 'Вуличні бої', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 38 38" fill="none"><circle cx="19" cy="19" r="19" fill="#00B280"/><path d="M18.8736 20.3452L19.194 20.0271L16.0897 16.9456L12.6987 20.3114L13.449 22.2628L8.521 27.1546L11.8841 30.493L14.2836 25.502L16.153 28.8246L17.6686 27.3202L16.5333 25.2533C17.091 25.1168 17.5314 24.8912 17.8476 24.5773C17.9702 24.4557 18.074 24.3212 18.1596 24.1731C18.4189 23.7242 18.4485 23.247 18.414 22.8833C20.3494 23.8122 21.9053 23.6488 21.9863 23.6398L22.1862 23.6161L22.6184 21.3369L22.2609 21.364C20.5725 21.4931 19.333 20.6976 18.8735 20.3454L18.8736 20.3452ZM17.6835 23.9027C17.4384 24.3253 16.9582 24.6112 16.26 24.7553L15.6142 23.5806L15.9105 23.2865C16.1545 23.5591 16.5677 23.8105 17.1945 23.7765L17.164 23.2326C16.6867 23.2581 16.4293 23.065 16.2981 22.9024L17.1042 22.1022C17.3385 22.2699 17.5707 22.4226 17.7994 22.5562C17.8612 22.7746 17.9866 23.377 17.6835 23.9027Z" fill="#141921"/><path d="M27.1501 8.66255L27.5382 9.04786L26.5679 10.0111L25.1674 8.62085L24.5226 11.2709L19.3882 16.3679L18.6122 15.5976L17.0598 17.1386L19.5823 19.6425L21.1346 18.1015L20.5526 17.5237L25.7921 12.3227L25.4041 11.9376L27.9266 9.4335L28.3147 9.81867L29.4787 8.66288L28.3144 7.50708L27.1505 8.66273L27.1501 8.66255ZM26.1799 10.3965L25.0201 11.5478L25.4713 9.69314L26.1799 10.3965Z" fill="#141921"/></svg>'},
                 {key: 'chemical', label: 'Хімічна загроза', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 38 38" fill="none"><circle cx="19" cy="19" r="19" fill="#D080FF"/><path fill-rule="evenodd" clip-rule="evenodd" d="M22.6397 10.6752C22.6397 12.3733 21.4992 13.8024 19.9495 14.2241L19.9495 15.3719C22.296 15.8238 24.0704 17.9196 24.0704 20.4366C24.0704 21.023 23.9741 21.5866 23.7967 22.1118L24.7908 22.6913C25.9273 21.547 27.7232 21.2642 29.1795 22.1132C30.9204 23.1281 31.5168 25.3758 30.5118 27.1336C29.5067 28.8914 27.2807 29.4937 25.5399 28.4788C24.0835 27.6298 23.4281 25.9179 23.8413 24.3519L22.8597 23.7797C21.9297 24.8884 20.5456 25.5915 19 25.5915C17.4544 25.5915 16.0703 24.8884 15.1403 23.7797L14.1587 24.3519C14.5719 25.9179 13.9165 27.6298 12.4601 28.4788C10.7193 29.4937 8.49329 28.8914 7.48823 27.1336C6.48317 25.3758 7.07962 23.1281 8.82044 22.1132C10.2768 21.2642 12.0727 21.547 13.2092 22.6913L14.2033 22.1118C14.0259 21.5866 13.9296 21.023 13.9296 20.4366C13.9296 17.9196 15.704 15.8239 18.0505 15.3719L18.0505 14.224C16.5009 13.8023 15.3604 12.3732 15.3604 10.6752C15.3604 8.64543 16.9899 7 19.0001 7C21.0102 7 22.6397 8.64544 22.6397 10.6752ZM21.3298 19.0642C20.5869 17.765 18.9416 17.3198 17.6549 18.0699C16.3682 18.82 15.9274 20.4814 16.6702 21.7806C17.4131 23.0799 19.0584 23.5251 20.3451 22.7749C21.6318 22.0248 22.0727 20.3635 21.3298 19.0642ZM22.5493 20.4366C22.5493 22.4435 20.9602 24.0704 19 24.0704C17.0398 24.0704 15.4507 22.4435 15.4507 20.4366C15.4507 18.4297 17.0398 16.8028 19 16.8028C20.9602 16.8028 22.5493 18.4297 22.5493 20.4366Z" fill="#141921"/></svg>'},
                 {key: 'nuclear', label: 'Ядерна загроза', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 38 38" fill="none"><circle cx="19" cy="19" r="19" fill="#E6CD40"/><path d="M25 8.35217C26.8242 9.41741 28.3391 10.9496 29.3923 12.7946C30.4455 14.6397 31 16.7326 31 18.8631L23.171 18.8631C23.171 18.1226 22.9783 17.3951 22.6122 16.7538C22.2461 16.1125 21.7196 15.5799 21.0855 15.2096L25 8.35217Z" fill="#141921"/><path d="M25 29.374C23.1758 30.4393 21.1064 31.0001 19 31.0001C16.8936 31.0001 14.8242 30.4393 13 29.374L16.9145 22.5165C17.5486 22.8868 18.2678 23.0817 19 23.0817C19.7322 23.0817 20.4514 22.8868 21.0855 22.5165L25 29.374Z" fill="#141921"/><path d="M7 18.8631C7 16.7326 7.55448 14.6397 8.60769 12.7946C9.66091 10.9496 11.1758 9.41741 13 8.35217L16.9145 15.2096C16.2804 15.5799 15.7539 16.1125 15.3878 16.7538C15.0217 17.3951 14.829 18.1226 14.829 18.8631L7 18.8631Z" fill="#141921"/><path d="M21.7781 18.8631C21.7781 20.4149 20.5343 21.6728 19 21.6728C17.4657 21.6728 16.222 20.4149 16.222 18.8631C16.222 17.3113 17.4657 16.0533 19 16.0533C20.5343 16.0533 21.7781 17.3113 21.7781 18.8631Z" fill="#141921"/></svg>'},
                 {key: 'drones', label: 'Загроза ударних БПЛА', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 32 32"><circle cx="16" cy="16" r="16" fill="#921D14"/><path fill-rule="evenodd" clip-rule="evenodd" d="M16 29.998c7.73 0 14-6.267 14-13.998S23.73 2.002 16 2.002 2 8.269 2 16s6.269 13.998 14 13.998M4.625 16C4.7 14.7 7.5 14.3 10.5 14.3h1l9.4-6 .5-.2h2.9v15.8h-2.9l-.5-.2-9.4-6h-1c-3 0-5.8-.4-5.875-1.7" fill="#fff"/></svg>'},
                 {key: 'missiles', label: 'Загроза крилатих та авіаційних ракет', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 24 24"><path d="M13,14H11V10H13M13,18H11V16H13M1,21H23L12,2L1,21Z"/></svg>'},
                 {key: 'kab', label: 'Загроза КАБ', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 24 24"><path d="M13,14H11V10H13M13,18H11V16H13M1,21H23L12,2L1,21Z"/></svg>'},
                 {key: 'ballistic', label: 'Загроза балістичних ракет', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 24 24"><path d="M13,14H11V10H13M13,18H11V16H13M1,21H23L12,2L1,21Z"/></svg>'},
                {key: 'explosion', label: 'Вибухи', 
                 icon: '<svg class="alert-detail-icon" viewBox="0 0 24 24"><path d="M13,14H11V10H13M13,18H11V16H13M1,21H23L12,2L1,21Z"/></svg>'}
            ];
            
            // Clear existing content
            alertsDetailsPanel.innerHTML = '';
            
            // Build alert rows using DOM APIs
            data.regions.forEach(region => {
                const row = document.createElement('div');
                row.className = 'alert-detail-row';
                
                const regionSpan = document.createElement('span');
                regionSpan.className = 'alert-detail-region';
                regionSpan.textContent = region.regionName;
                row.appendChild(regionSpan);
                
                alertTypes.forEach(type => {
                    if (region.alerts && region.alerts[type.key]) {
                        const iconSpan = document.createElement('span');
                        iconSpan.setAttribute('title', type.label);
                        // Icons are from static alertTypes array, safe to use innerHTML
                        iconSpan.innerHTML = type.icon;
                        row.appendChild(iconSpan);
                    }
                });
                
                alertsDetailsPanel.appendChild(row);
            });
        })
        .catch(err => {
            console.error('Error fetching alerts info:', err);
            const ac = document.getElementById('alertsContent');
            if (ac) ac.innerHTML = '<span class="alerts-error">Помилка завантаження</span>';
            const adp = document.getElementById('alertsDetailsPanel');
            if (adp) adp.innerHTML = '';
        });
}

// Settings update helpers
function updateParameter(name, value) {
    fetch('/parameter', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'name=' + encodeURIComponent(name) + '&value=' + encodeURIComponent(value)
    })
        .then(r => {
            if (!r.ok) {
                console.error('Error updating parameter:', name, value);
            } else if (name === 'hardware') {
                refreshModePins();
            }
        })
        .catch(e => console.error('Network error:', e));
}

// Піни buzzer/DF залежать від режиму (hardware): після його зміни підтягуємо ефективні значення з пристрою,
// інакше джерело звуку блокується/розблоковується за застарілими значеннями прихованих полів
function refreshModePins() {
    fetch('/ui-schema/controls/values')
        .then(r => r.json())
        .then(data => {
            for (const [name, value] of data.values) {
                if (name !== 'buzzer_pin' && name !== 'df_rx_pin' && name !== 'df_tx_pin') continue;
                const el = document.getElementById(name);
                if (el) el.value = value;
            }
            // піни змінила сама зміна режиму (дію ініціював юзер): якщо джерело стало недоступним,
            // 'df_rx_pin' змусить updateSoundSourceOptions() відправити sound_source=-1 і не лишити NVS з ss=1/2
            updateAllVisibilities('df_rx_pin');
        })
        .catch(e => console.error('Error refreshing mode pins:', e));
}

function updateSliderValue(name, value) {
    const inputElement = document.getElementById(name + 'Input');
    if (inputElement) {
        inputElement.value = value;
    }
}

function updateBoolParameter(name, checked) {
    fetch('/parameter', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'name=' + encodeURIComponent(name) + '&value=' + (checked ? 1 : 0)
    });
}

function updateColor(name, value) {
    fetch('/color', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'name=' + encodeURIComponent(name) + '&value=' + encodeURIComponent(value)
    });
}

function updateTextParameter(name, value) {
    return fetch('/text', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'name=' + encodeURIComponent(name) + '&value=' + encodeURIComponent(value)
    }).then(r => {
        if (!r.ok) {
            return r.json()
                .then(data => { throw new Error((data && data.error) || 'Помилка оновлення параметра'); },
                      ()    => { throw new Error('Помилка оновлення параметра'); });
        }
    });
}

// Settings backup/restore/reset functions
function downloadSettingsBackup() {
    fetch('/settings/backup')
        .then(response => {
            if (!response.ok) {
                throw new Error('Failed to download backup');
            }
            return response.blob();
        })
        .then(blob => {
            // Get filename from Content-Disposition header or use default
            const url = window.URL.createObjectURL(blob);
            const a = document.createElement('a');
            a.style.display = 'none';
            a.href = url;
            
            // Generate filename with timestamp
            const now = new Date();
            const timestamp = now.getFullYear() + 
                              String(now.getMonth() + 1).padStart(2, '0') + 
                              String(now.getDate()).padStart(2, '0') + '_' +
                              String(now.getHours()).padStart(2, '0') + 
                              String(now.getMinutes()).padStart(2, '0') + 
                              String(now.getSeconds()).padStart(2, '0');
            a.download = 'settings_backup_' + timestamp + '.json';
            
            document.body.appendChild(a);
            a.click();
            window.URL.revokeObjectURL(url);
            document.body.removeChild(a);
            
            console.log('Settings backup downloaded successfully');
        })
        .catch(error => {
            console.error('Error downloading backup:', error);
            alert('Помилка завантаження backup: ' + error.message);
        });
}

function restoreSettingsBackup(file) {
    if (!file) {
        console.error('No file provided');
        return;
    }
    
    // Read file content
    const reader = new FileReader();
    reader.onload = function(e) {
        try {
            const content = e.target.result;
            
            // Validate JSON
            const data = JSON.parse(content);
            if (!data.settings) {
                throw new Error('Invalid backup format: missing settings');
            }
            
            // Confirm restore
            const confirmMsg = 'Відновити налаштування з backup?\n\n' +
                             (data.fw_version ? 'Версія прошивки: ' + data.fw_version + '\n' : '') +
                             (data.time ? 'Дата backup: ' + data.time + '\n' : '') +
                             '\nПісля відновлення сторінка перезавантажиться.';
            
            if (!confirm(confirmMsg)) {
                return;
            }
            
            // Send restore request
            fetch('/settings/restore', {
                method: 'POST',
                headers: {'Content-Type': 'application/json'},
                body: content
            })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        alert('Налаштування успішно відновлено!\n\nСторінка перезавантажиться через 2 секунди.');
                        setTimeout(() => {
                            window.location.reload();
                        }, 2000);
                    } else {
                        throw new Error(data.error || 'Unknown error');
                    }
                })
                .catch(error => {
                    console.error('Error restoring settings:', error);
                    alert('Помилка відновлення налаштувань: ' + error.message);
                });
            
        } catch (error) {
            console.error('Error parsing backup file:', error);
            alert('Помилка читання backup файлу: ' + error.message);
        }
    };
    
    reader.onerror = function() {
        console.error('Error reading file');
        alert('Помилка читання файлу');
    };
    
    reader.readAsText(file);
}

function resetSettings() {
    const confirmMsg = 'Скинути всі налаштування до початкових?\n\n' +
                      'УВАГА: Цю дію неможливо скасувати!\n' +
                      'Рекомендується створити backup перед скиданням.\n\n' +
                      'Після скидання пристрій автоматично перезавантажиться.';
    
    if (!confirm(confirmMsg)) {
        return;
    }
    
    // Double confirmation for safety
    if (!confirm('Ви впевнені? Всі налаштування будуть скинуті!\n\nПристрій перезавантажиться.')) {
        return;
    }
    
    fetch('/settings/reset', {
        method: 'POST'
    })
        .then(response => response.json())
        .then(data => {
            if (data.success) {
                alert('Налаштування успішно скинуто до початкових!\n\nПристрій перезавантажується...\nНатисніть ОК для перезавантаження сторінки налаштувань.');
                setTimeout(() => {
                    window.location.reload();
                }, 1000);
            } else {
                throw new Error(data.error || 'Unknown error');
            }
        })
        .catch(error => {
            console.error('Error resetting settings:', error);
            alert('Помилка скидання налаштувань: ' + error.message);
        });
}

// Simple markdown to HTML converter for GitHub-style markdown
function markdownToHtml(markdown) {
    if (!markdown) return '';
    
    let html = markdown;
    
    // Headers
    html = html.replace(/^### (.*?)$/gm, '<h3>$1</h3>');
    html = html.replace(/^## (.*?)$/gm, '<h2>$1</h2>');
    html = html.replace(/^# (.*?)$/gm, '<h1>$1</h1>');
    
    // Bold
    html = html.replace(/\*\*(.*?)\*\*/g, '<strong>$1</strong>');
    html = html.replace(/__(.+?)__/g, '<strong>$1</strong>');
    
    // Italic
    html = html.replace(/\*(.*?)\*/g, '<em>$1</em>');
    html = html.replace(/_(.+?)_/g, '<em>$1</em>');
    
    // Code blocks with triple backticks
    html = html.replace(/```([\s\S]*?)```/g, '<pre><code>$1</code></pre>');
    
    // Inline code
    html = html.replace(/`([^`]+)`/g, '<code>$1</code>');
    
    // Blockquotes
    html = html.replace(/^> (.*?)$/gm, '<blockquote>$1</blockquote>');
    html = html.replace(/<\/blockquote>\n<blockquote>/g, '\n');
    
    // Unordered lists
    html = html.replace(/^\* (.*?)$/gm, '<li>$1</li>');
    html = html.replace(/^\- (.*?)$/gm, '<li>$1</li>');
    html = html.replace(/^  \* (.*?)$/gm, '<li style="margin-left: 20px;">$1</li>');
    html = html.replace(/^  \- (.*?)$/gm, '<li style="margin-left: 20px;">$1</li>');
    html = html.replace(/(<li>.*?<\/li>)/gs, '<ul>$1</ul>');
    html = html.replace(/<\/li>\s*<ul>/g, '<ul>');
    html = html.replace(/<\/ul>\s*<li>/g, '<li>');
    
    // Line breaks - convert paragraphs
    const lines = html.split('\n');
    let result = '';
    let inBlock = false;
    
    for (let i = 0; i < lines.length; i++) {
        const line = lines[i];
        
        if (line.match(/^<(h|ul|pre|ol)/)) {
            result += line;
            inBlock = true;
        } else if (line.match(/^<\/(h|ul|pre|ol)/)) {
            result += line;
            inBlock = false;
        } else if (line.trim() === '') {
            if (!inBlock) result += '<br>';
        } else if (line.match(/^<li>/)) {
            result += line;
        } else if (!inBlock && line.trim()) {
            result += '<p>' + line + '</p>';
        } else {
            result += line;
        }
    }
    
    return result;
}

// Release notes cache to avoid redundant GitHub API calls
const releaseNotesCache = {};

// Global reference to lists for dynamic updates
let globalLists = {};

// Update firmware_id dropdown options based on selected channel
function updateFirmwareIdOptions(channelValue) {
    const firmwareSelect = document.getElementById('firmware_id');
    if (!firmwareSelect) return;
    
    // Determine which list to use based on channel
    const listName = channelValue === '0' ? 'firmware_versions_prod' : 'firmware_versions_beta';
    const opts = globalLists[listName] || [];
    
    // Store current selection
    const currentValue = firmwareSelect.value;
    
    // Clear existing options
    firmwareSelect.innerHTML = '';
    
    // Add new options
    let hasCurrentValue = false;
    for (const o of opts) {
        const el = optionEl(o[0], o[1], o[2], o[3]);
        if (String(o[0]) === currentValue) {
            el.selected = true;
            hasCurrentValue = true;
        }
        firmwareSelect.appendChild(el);
    }
    
    // If current value not in new list, select first option
    if (!hasCurrentValue && opts.length > 0) {
        firmwareSelect.value = opts[0][0];
    }
    
    // Update release notes for the selected version
    const releaseNotesPanel = document.getElementById('releaseNotesPanel');
    if (releaseNotesPanel && firmwareSelect.value) {
        loadReleaseNotes(firmwareSelect.value, releaseNotesPanel);
    }
}

// Load release notes for a specific firmware version from GitHub
async function loadReleaseNotes(version, panel) {
    if (!panel || !version) return;
    
    // Check cache first
    if (releaseNotesCache[version]) {
        const html = releaseNotesCache[version];
        panel.innerHTML = '<div class="release-notes-content">' + html + '</div>';
        panel.scrollTop = 0;
        return;
    }
    
    panel.innerHTML = '<span class="release-notes-loading">Завантаження...</span>';
    
    try {
        // Fetch release notes from GitHub API
        const githubApiUrl = 'https://api.github.com/repos/J-A-A-M/jaam_fusion/releases/tags/' + encodeURIComponent(version);
        const response = await fetch(githubApiUrl, {
            headers: {
                'Accept': 'application/vnd.github.v3+json'
            }
        });
        
        if (!response.ok) {
            if (response.status === 404) {
                panel.innerHTML = '<span class="release-notes-error">Версія ' + version + ' не знайдена на GitHub</span>';
            } else {
                panel.innerHTML = '<span class="release-notes-error">Помилка завантаження від GitHub</span>';
            }
            return;
        }
        
        const data = await response.json();
        if (data.body) {
            const html = markdownToHtml(data.body);
            // Store in cache
            releaseNotesCache[version] = html;
            panel.innerHTML = '<div class="release-notes-content">' + html + '</div>';
            panel.scrollTop = 0;
        } else {
            panel.innerHTML = '<span class="release-notes-error">Release notes порожні</span>';
        }
    } catch (err) {
        console.error('Error loading release notes from GitHub:', err);
        panel.innerHTML = '<span class="release-notes-error">Помилка мережі при завантаженні</span>';
    }
}

// Dynamic UI rendering (from /ui-schema)
async function fetchSchema() {
    const h = window.JAAM_HASHES || {};
    const [models, sections, dropdownLists, controls, controlsValues] = await Promise.all([
        fetch('/ui-schema/models' + (h.uiModels ? '?v=' + h.uiModels : '')).then(r => r.json()),
        fetch('/ui-schema/sections' + (h.uiSections ? '?v=' + h.uiSections : '')).then(r => r.json()),
        fetch('/ui-schema/dropdown_lists').then(r => r.json()),
        fetch('/ui-schema/controls' + (h.uiControls ? '?v=' + h.uiControls : '')).then(r => r.json()),
        fetch('/ui-schema/controls/values').then(r => r.json())
    ]);
    
    // Merge controls with values
    const mergedControls = mergeControlsWithValues(controls.controls, controlsValues.values, models);
    
    return {
        models: models,
        sections: sections,
        dropdown_lists: dropdownLists.dropdown_lists,
        controls: mergedControls
    };
}

function mergeControlsWithValues(controls, values, models) {
    // Create a map of values by name for quick lookup
    const valueMap = {};
    for (const [name, value] of values) {
        valueMap[name] = value;
    }
    
    // Merge values into controls based on control type
    return controls.map(ctrl => {
        const type = ctrl[0];
        const modelDef = models[type];
        if (!modelDef) return ctrl;
        
        // Find the position of 'name' field in the model
        const nameIndex = modelDef.indexOf('name');
        if (nameIndex === -1 || nameIndex >= ctrl.length) return ctrl;
        
        // Name is at modelIndex, but in ctrl array it's at modelIndex + 1 (due to type at position 0)
        const name = ctrl[nameIndex + 1];
        
        // If we don't have a value for this control, return as is
        if (!(name in valueMap)) return ctrl;
        
        const value = valueMap[name];
        
        // Insert the value at the correct position based on model definition
        const currentIndex = modelDef.indexOf('current');
        if (currentIndex === -1) return ctrl;
        
        // Create a new array with the value inserted at the current position
        // Model indices don't include 'type' (which is at position 0), so we add 1
        const mergedCtrl = [...ctrl];
        mergedCtrl.splice(currentIndex + 1, 0, value);
        
        return mergedCtrl;
    });
}

function optionEl(id, name, sub, disabled) {
    const opt = document.createElement('option');
    opt.value = id;
    opt.textContent = sub ? ('-- ' + name) : name;
    if (disabled) {
        opt.disabled = true;
    }
    return opt;
}

function labelEl(text) {
    const label = document.createElement('label');
    label.className = 'label';
    label.textContent = text;
    return label;
}

function groupDiv() {
    const div = document.createElement('div');
    div.className = 'form-group';
    return div;
}

function renderPasswordControl(ctrl) {
    const [_, name, label, current, placeholder, section, visibility] = ctrl;
    const div = document.createElement('div');
    div.className = 'text-input-container';

    const SVG_EYE_ON = '<svg viewBox="0 0 24 24"><path d="M12,9A3,3 0 0,1 15,12A3,3 0 0,1 12,15A3,3 0 0,1 9,12A3,3 0 0,1 12,9M12,4.5C17,4.5 21.27,7.61 23,12C21.27,16.39 17,19.5 12,19.5C7,19.5 2.73,16.39 1,12C2.73,7.61 7,4.5 12,4.5M3.18,12C4.83,15.36 8.24,17.5 12,17.5C15.76,17.5 19.17,15.36 20.82,12C19.17,8.64 15.76,6.5 12,6.5C8.24,6.5 4.83,8.64 3.18,12Z"/></svg>';
    const SVG_EYE_OFF = '<svg viewBox="0 0 24 24"><path d="M11.83,9L15,12.16C15,12.11 15,12.05 15,12A3,3 0 0,0 12,9C11.94,9 11.89,9 11.83,9M7.53,9.8L9.08,11.35C9.03,11.56 9,11.77 9,12A3,3 0 0,0 12,15C12.22,15 12.44,14.97 12.65,14.92L14.2,16.47C13.53,16.8 12.79,17 12,17A5,5 0 0,1 7,12C7,11.21 7.2,10.47 7.53,9.8M2,4.27L4.28,6.55L4.73,7C3.08,8.3 1.78,10 1,12C2.73,16.39 7,19.5 12,19.5C13.55,19.5 15.03,19.2 16.38,18.66L16.81,19.08L19.73,22L21,20.73L3.27,3M12,4.5C17,4.5 21.27,7.61 23,12C22.32,13.76 21.26,15.31 19.93,16.57L18.5,15.14C19.54,14.23 20.39,13.07 20.82,12C19.17,8.64 15.76,6.5 12,6.5C10.91,6.5 9.84,6.68 8.84,7L7.3,5.47C8.74,4.85 10.33,4.5 12,4.5Z"/></svg>';

    function makeToggle(input) {
        const btn = document.createElement('button');
        btn.type = 'button';
        btn.className = 'password-toggle';
        btn.title = 'Показати / сховати пароль';
        btn.innerHTML = SVG_EYE_ON;
        btn.addEventListener('click', () => {
            const hidden = input.type === 'password';
            input.type = hidden ? 'text' : 'password';
            btn.innerHTML = hidden ? SVG_EYE_OFF : SVG_EYE_ON;
        });
        return btn;
    }

    function checkComplexity(val) {
        return {
            len:   val.length >= 8,
            upper: /\p{Lu}/u.test(val),
            lower: /\p{Ll}/u.test(val),
            digit: /\p{Nd}/u.test(val),
        };
    }

    // --- Password field ---
    const lab = document.createElement('label');
    lab.htmlFor = name;
    lab.textContent = label + ':';

    const wrapper = document.createElement('div');
    wrapper.className = 'password-wrapper';

    const inp = document.createElement('input');
    inp.type = 'password';
    inp.id = name;
    inp.value = '';
    inp.placeholder = current ? '••••••••' : (placeholder || '');
    inp.className = 'text-input';
    inp.autocomplete = 'new-password';
    inp.maxLength = 128;

    wrapper.appendChild(inp);
    wrapper.appendChild(makeToggle(inp));

    // --- Complexity checklist ---
    const rules = [
        { key: 'len',   text: 'Мін. 8 символів' },
        { key: 'upper', text: 'Велика літера (A–Z)' },
        { key: 'lower', text: 'Мала літера (a–z)' },
        { key: 'digit', text: 'Цифра (0–9)' },
    ];
    const checklist = document.createElement('ul');
    checklist.className = 'pw-checklist';
    const ruleEls = {};
    rules.forEach(r => {
        const li = document.createElement('li');
        li.className = 'pw-rule';
        li.textContent = r.text;
        ruleEls[r.key] = li;
        checklist.appendChild(li);
    });

    // --- Confirm field ---
    const confirmLabel = document.createElement('label');
    confirmLabel.textContent = 'Підтвердження паролю:';
    confirmLabel.htmlFor = name + '_confirm';
    confirmLabel.style.marginTop = '10px';
    confirmLabel.style.display = 'block';

    const confirmWrapper = document.createElement('div');
    confirmWrapper.className = 'password-wrapper';

    const confirmInp = document.createElement('input');
    confirmInp.type = 'password';
    confirmInp.id = name + '_confirm';
    confirmInp.placeholder = 'Повторіть пароль';
    confirmInp.className = 'text-input';
    confirmInp.autocomplete = 'new-password';
    confirmInp.maxLength = 128;

    confirmWrapper.appendChild(confirmInp);
    confirmWrapper.appendChild(makeToggle(confirmInp));

    const mismatchMsg = document.createElement('div');
    mismatchMsg.className = 'pw-mismatch';
    mismatchMsg.textContent = 'Паролі не збігаються';

    // --- Save button ---
    const saveBtn = document.createElement('button');
    saveBtn.type = 'button';
    saveBtn.className = 'form-button';
    saveBtn.textContent = 'Зберегти пароль';
    saveBtn.disabled = true;
    saveBtn.style.marginTop = '10px';
    saveBtn.style.width = '100%';

    const savedMsg = document.createElement('div');
    savedMsg.className = 'pw-saved';
    savedMsg.textContent = 'Пароль збережено';

    const errorMsg = document.createElement('div');
    errorMsg.className = 'pw-error';
    errorMsg.style.display = 'none';

    // --- Logic ---
    let savedValue = current;

    function validate() {
        const val = inp.value;
        const c = checkComplexity(val);
        rules.forEach(r => {
            ruleEls[r.key].classList.toggle('pw-rule-ok', c[r.key]);
        });
        const allOk = c.len && c.upper && c.lower && c.digit;
        const match = val === confirmInp.value && confirmInp.value.length > 0;
        const changed = val !== savedValue;
        mismatchMsg.style.display = (confirmInp.value.length > 0 && !match) ? 'block' : 'none';
        saveBtn.disabled = !(allOk && match && changed);
    }

    saveBtn.addEventListener('click', async () => {
        const val = inp.value;
        saveBtn.disabled = true;
        errorMsg.style.display = 'none';
        try {
            await updateTextParameter(name, val);
            savedValue = val;
            inp.value = '';
            confirmInp.value = '';
            inp.placeholder = '••••••••';
            savedMsg.style.display = 'block';
            setTimeout(() => { savedMsg.style.display = 'none'; }, 2500);
        } catch (e) {
            errorMsg.textContent = e.message || 'Помилка збереження пароля';
            errorMsg.style.display = 'block';
            setTimeout(() => { errorMsg.style.display = 'none'; }, 4000);
        } finally {
            validate();
        }
    });

    inp.addEventListener('input', validate);
    confirmInp.addEventListener('input', validate);

    div.appendChild(lab);
    div.appendChild(wrapper);
    div.appendChild(checklist);
    div.appendChild(confirmLabel);
    div.appendChild(confirmWrapper);
    div.appendChild(mismatchMsg);
    div.appendChild(saveBtn);
    div.appendChild(savedMsg);
    div.appendChild(errorMsg);

    if (visibility && visibility.trim() !== '') {
        div.setAttribute('data-visibility', visibility);
        updateElementVisibility(div);
    }

    return div;
}

function renderControl(ctrl, lists) {
    const type = ctrl[0];
    
    if (type === 'label') {
        const [_, text, section, visibility] = ctrl;
        const el = labelEl(text);
        if (visibility && visibility.trim() !== '') {
            el.setAttribute('data-visibility', visibility);
            updateElementVisibility(el);
        }
        return el;
    }
    
    if (type === 'info') {
        const [_, text, color, icon, section, visibility] = ctrl;
        const div = document.createElement('div');
        div.className = 'info-panel';
        div.style.backgroundColor = color + '20'; // Add transparency
        div.style.borderColor = color;
        div.style.color = color;
        
        const metric = document.createElement('div');
        metric.className = 'info-metric';
        
        // Create SVG icon using the same method as system-metric
        const svgStr = `<svg class='info-icon' viewBox='0 0 24 24'><path d='${icon}'/></svg>`;
        const iconNode = svgNode(svgStr);
        if (iconNode.nodeType !== 3) {
            iconNode.classList.add('info-icon');
        }
        
        const textSpan = document.createElement('span');
        textSpan.className = 'info-text';
        textSpan.textContent = text;
        
        metric.appendChild(iconNode);
        metric.appendChild(textSpan);
        div.appendChild(metric);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    if (type === 'dropdown') {
        const [_, name, label, list, current, section, visibility] = ctrl;
        const opts = lists[list] || [];

        const div = groupDiv();

        const lab = document.createElement('label');
        lab.htmlFor = name;
        lab.textContent = label + ':';

        const sel = document.createElement('select');
        sel.className = 'form-control';
        sel.id = name;
        sel.name = name;

        for (const o of opts) {
            const el = optionEl(o[0], o[1], o[2], o[3]);
            if (String(o[0]) === String(current)) el.selected = true;
            sel.appendChild(el);
        }
        sel.onchange = (e) => {
            updateParameter(name, e.target.value);
            
            // Handle fw_update_channel change - update firmware_id options
            if (name === 'fw_update_channel') {
                updateFirmwareIdOptions(e.target.value);
            }
        };
        
        div.appendChild(lab);
        div.appendChild(sel);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    if (type === 'dropdown_confirm') {
        const [_, name, label, list, current, section, visibility] = ctrl;
        const div = groupDiv();
        
        const lab = document.createElement('label');
        lab.htmlFor = name;
        lab.textContent = label + ':';
        
        const sel = document.createElement('select');
        sel.className = 'form-control';
        sel.id = name;
        sel.name = name;
        
        // Use provided list as default (will be updated by updateFirmwareIdOptions for firmware_id)
        const opts = lists[list] || [];
        for (const o of opts) {
            const el = optionEl(o[0], o[1], o[2], o[3]);
            if (String(o[0]) === String(current)) el.selected = true;
            sel.appendChild(el);
        }
        
        // Create release notes panel (for firmware_id only)
        let releaseNotesPanel = null;
        
        // Handle firmware_id specific logic
        if (name === 'firmware_id') {
            releaseNotesPanel = document.createElement('div');
            releaseNotesPanel.className = 'release-notes-panel';
            releaseNotesPanel.id = 'releaseNotesPanel';
            releaseNotesPanel.innerHTML = '<span class="release-notes-loading">Завантаження...</span>';
            releaseNotesPanel.style.marginTop = '12px';
            releaseNotesPanel.style.marginBottom = '12px';
            
            sel.onchange = (e) => {
                const version = e.target.value;
                loadReleaseNotes(version, releaseNotesPanel);
            };
            
            // Load initial release notes from selected dropdown value
            loadReleaseNotes(sel.value, releaseNotesPanel);
        }
        
        // Create confirm button
        const confirmBtn = document.createElement('button');
        confirmBtn.type = 'button';
        confirmBtn.className = 'form-button confirm-button';
        confirmBtn.textContent = 'Оновити';
        confirmBtn.style.marginTop = '8px';

        confirmBtn.onclick = () => {
            // Add confirmation dialog for firmware update
            if (name === 'firmware_id') {
                const selectedVersion = sel.value;
                const confirmMsg = 'Оновити прошивку до версії ' + selectedVersion + '?\n\n' +
                                  'УВАГА: Під час оновлення пристрій перезавантажиться.\n' +
                                  'Не вимикайте живлення під час процесу оновлення!\n\n' +
                                  'Продовжити оновлення?';
                
                if (!confirm(confirmMsg)) {
                    return;
                }
            }
            updateParameter(name, sel.value);
        };
        
        div.appendChild(lab);
        div.appendChild(sel);
        if (releaseNotesPanel) {
            div.appendChild(releaseNotesPanel);
        }
        div.appendChild(confirmBtn);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    if (type === 'bool') {
        const [_, name, label, current, section, visibility] = ctrl;
        const div = document.createElement('div');
        div.className = 'switch-container';
        
        const lab = document.createElement('label');
        lab.htmlFor = name;
        lab.textContent = label;
        
        const input = document.createElement('input');
        input.type = 'checkbox';
        input.id = name;
        input.className = 'switch';
        input.checked = !!current;
        input.onchange = (e) => updateBoolParameter(name, e.target.checked);
        
        div.appendChild(lab);
        div.appendChild(input);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    if (type === 'text') {
        const [_, name, label, current, placeholder, section, visibility] = ctrl;
        const div = document.createElement('div');
        div.className = 'text-input-container';
        
        const lab = document.createElement('label');
        lab.htmlFor = name;
        lab.textContent = label + ':';
        
        const inp = document.createElement('input');
        inp.type = 'text';
        inp.id = name;
        inp.value = current;
        inp.placeholder = placeholder || '';
        inp.className = 'text-input';
        inp.onchange = (e) => updateTextParameter(name, e.target.value).catch(() => {});
        
        div.appendChild(lab);
        div.appendChild(inp);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    if (type === 'password') {
        return renderPasswordControl(ctrl);
    }

    if (type === 'color') {
        const [_, name, label, current, section, visibility] = ctrl;
        const div = document.createElement('div');
        div.className = 'color-picker-container';
        
        const lab = document.createElement('label');
        lab.htmlFor = name;
        lab.className = 'color-label';
        lab.textContent = label;
        
        const inp = document.createElement('input');
        inp.type = 'color';
        inp.id = name;
        inp.className = 'color-input';
        inp.value = current;
        inp.onchange = (e) => updateColor(name, e.target.value);
        
        div.appendChild(lab);
        div.appendChild(inp);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    if (type === 'slider') {
        const [_, name, label, min, max, step, current, section, unit, visibility] = ctrl;
        const div = document.createElement('div');
        div.className = 'slider-container';

        const header = document.createElement('div');
        header.className = 'slider-header';

        const lab = document.createElement('label');
        lab.htmlFor = name;
        lab.id = name + 'Label';
        lab.className = 'slider-label';
        lab.textContent = label + ':';

        header.appendChild(lab);

        const unitStr = unit || '';
        const minNum = Number(min);
        const maxNum = Number(max);

        const rng = document.createElement('input');
        rng.type = 'range';
        rng.min = min;
        rng.max = max;
        rng.step = step;
        rng.value = current;
        rng.className = 'slider';
        rng.id = name;

        const inp = document.createElement('input');
        inp.type = 'number';
        inp.id = name + 'Input';
        inp.className = 'slider-input';
        inp.setAttribute('aria-labelledby', name + 'Label');
        inp.min = min;
        inp.max = max;
        inp.step = step;
        inp.value = current;
        inp.oninput = (e) => {
            const val = Number(e.target.value);
            if (!Number.isFinite(val)) return;
            rng.value = Math.min(maxNum, Math.max(minNum, val));
        };
        inp.onchange = (e) => {
            const val = Number(e.target.value);
            const clamped = Number.isFinite(val) ? Math.min(maxNum, Math.max(minNum, val)) : Number(rng.value);
            inp.value = clamped;
            rng.value = clamped;
            updateParameter(name, clamped);
        };

        rng.oninput = (e) => updateSliderValue(name, e.target.value);
        rng.onchange = (e) => updateParameter(name, e.target.value);

        const row = document.createElement('div');
        row.className = 'slider-row';
        row.appendChild(rng);
        row.appendChild(inp);

        if (unitStr) {
            const unitSpan = document.createElement('span');
            unitSpan.className = 'slider-unit';
            unitSpan.textContent = unitStr;
            row.appendChild(unitSpan);
        }

        div.appendChild(header);
        div.appendChild(row);

        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }

        return div;
    }
    
    if (type === 'button') {
        const [_, name, label, color, url, section, visibility] = ctrl;
        const div = document.createElement('div');
        div.className = 'button-container';
        
        // For settings management buttons
        if (name === 'settings_backup' || name === 'settings_restore' || name === 'settings_reset') {
            div.className = 'button-container button-settings';
        }
        
        const btn = document.createElement('button');
        btn.type = 'button';
        btn.className = 'form-button';
        btn.textContent = label;
        btn.style.backgroundColor = color;
        btn.style.borderColor = color;
        
        // Handle special button actions
        if (name === 'settings_backup') {
            btn.onclick = () => downloadSettingsBackup();
        } else if (name === 'settings_restore') {
            btn.onclick = () => {
                // Create a hidden file input
                const fileInput = document.createElement('input');
                fileInput.type = 'file';
                fileInput.accept = '.json';
                fileInput.style.display = 'none';
                
                // Cleanup function
                const cleanup = () => {
                    if (fileInput.parentNode) {
                        document.body.removeChild(fileInput);
                    }
                };
                
                // Handle file selection
                fileInput.onchange = (e) => {
                    const file = e.target.files[0];
                    if (file) {
                        restoreSettingsBackup(file);
                    }
                    cleanup();
                };
                
                // Handle dialog close without file selection
                // When file picker is closed, window regains focus
                const handleFocus = () => {
                    // Small delay to ensure onchange fires first if file was selected
                    setTimeout(() => {
                        if (fileInput.parentNode && !fileInput.files.length) {
                            cleanup();
                        }
                        window.removeEventListener('focus', handleFocus);
                    }, 300);
                };
                
                window.addEventListener('focus', handleFocus);
                
                document.body.appendChild(fileInput);
                fileInput.click();
            };
        } else if (name === 'settings_reset') {
            btn.onclick = () => resetSettings();
        } else if (name === 'wifi_settings') {
            btn.onclick = () => {
                // Get current IP and construct WiFi settings URL
                const currentHost = window.location.hostname;
                const wifiUrl = `http://${currentHost}:8080/0wifi`;
                const w = window.open(wifiUrl, '_blank', 'noopener,noreferrer');
                if (w) w.opener = null;
            };
        } else if (url) {
            btn.onclick = () => {
                const w = window.open(url, '_blank', 'noopener,noreferrer');
                if (w) w.opener = null;
            };
        }
        
        div.appendChild(btn);
        
        if (visibility && visibility.trim() !== '') {
            div.setAttribute('data-visibility', visibility);
            updateElementVisibility(div);
        }
        
        return div;
    }
    
    return document.createTextNode('');
}

// Visibility management for conditional showing/hiding of elements
function updateElementVisibility(element) {
    const visibility = element.getAttribute('data-visibility');
    if (!visibility) return;
    
    const conditions = visibility.split(',').map(c => c.trim());
    
    // Group conditions by field name and operator
    const conditionGroups = {};
    for (const condition of conditions) {
        const match = condition.match(/(\w+)(!=|==)(-?\d+)/);
        if (match) {
            const [_, field, operator] = match;
            const key = `${field}_${operator}`;
            if (!conditionGroups[key]) {
                conditionGroups[key] = [];
            }
            conditionGroups[key].push(condition);
        }
    }
    
    // For == operator: OR logic (any condition in group must be true)
    // For != operator: AND logic (all conditions in group must be true)
    // Groups are combined with AND logic
    let shouldShow = true;
    
    for (const key in conditionGroups) {
        const group = conditionGroups[key];
        const isEqualityOperator = key.endsWith('_==');
        let groupSatisfied;
        
        if (isEqualityOperator) {
            // OR logic for == : at least one must be true
            groupSatisfied = false;
            for (const condition of group) {
                if (evaluateCondition(condition)) {
                    groupSatisfied = true;
                    break;
                }
            }
        } else {
            // AND logic for != : all must be true
            groupSatisfied = true;
            for (const condition of group) {
                if (!evaluateCondition(condition)) {
                    groupSatisfied = false;
                    break;
                }
            }
        }
        
        if (!groupSatisfied) {
            shouldShow = false;
            break;
        }
    }
    
    if (shouldShow) {
        element.classList.remove('hidden');
    } else {
        element.classList.add('hidden');
    }
}

function evaluateCondition(condition) {
    // Format: "hardware!=0" means hardware != 0
    const match = condition.match(/(\w+)(!=|==)(-?\d+)/);
    if (!match) return true;
    
    const [_, field, operator, value] = match;
    const hwSelect = document.getElementById(field);
    if (!hwSelect) return true;
    
    // For checkboxes, convert checked state to "1" or "0" for comparison
    let currentValue;
    if (hwSelect.type === 'checkbox') {
        currentValue = hwSelect.checked ? '1' : '0';
    } else {
        currentValue = hwSelect.value;
    }
    
    if (operator === '!=') {
        return String(currentValue) !== String(value);
    } else if (operator === '==') {
        return String(currentValue) === String(value);
    }
    
    return true;
}

function setupVisibilityListeners() {
    // Get all elements that have data-visibility or are select/input elements that affect visibility
    const triggerElements = document.querySelectorAll('select, input[type="checkbox"]');

    triggerElements.forEach(el => {
        el.addEventListener('change', () => {
            updateAllVisibilities(el.id);
        });
    });

    // Текстові поля: видимість оновлюємо на кожен символ, а скидання джерела (відправка на пристрій) -
    // лише на change (blur/Enter), щоб проміжне значення на кшталт «-» у піні не вимикало звук
    const textInputs = document.querySelectorAll('input[type="text"]');
    textInputs.forEach(el => {
        el.addEventListener('input', () => {
            updateAllVisibilities(null, true);
        });
        el.addEventListener('change', () => {
            updateAllVisibilities(el.id);
        });
    });
}

// changedFieldId - id поля, яке реально змінив юзер; null при первинному рендері сторінки
// skipSourceReset - під час набору тексту (input) лише оновлюємо доступність опцій, не чіпаючи вибране джерело
function updateAllVisibilities(changedFieldId = null, skipSourceReset = false) {
    updateSoundSourceOptions(changedFieldId, skipSourceReset);
    const elements = document.querySelectorAll('[data-visibility]');
    elements.forEach(el => updateElementVisibility(el));
}

// Buzzer (значення '0') та DF Player PRO/Mini (значення '1'/'2' - мають збігатись з
// DFBackend::PRO/MINI в JaamSound.h) вибирані лише коли задані відповідні піни
function updateSoundSourceOptions(changedFieldId = null, skipSourceReset = false) {
    const sel = document.getElementById('sound_source');
    if (!sel) return;
    const buzzerPinSet = evaluateCondition('buzzer_pin!=-1');
    const dfPinsSet = evaluateCondition('df_rx_pin!=-1') && evaluateCondition('df_tx_pin!=-1');
    let selectedNowDisabled = false;
    for (const opt of sel.options) {
        if (opt.value === '0') {
            opt.disabled = !buzzerPinSet;
        } else if (opt.value === '1' || opt.value === '2') {
            opt.disabled = !dfPinsSet;
        } else {
            continue;
        }
        if (opt.disabled && opt.selected) selectedNowDisabled = true;
    }
    if (selectedNowDisabled && !skipSourceReset) {
        // Візуально завжди підправляємо <select>, інакше на первинному рендері (збережено джерело,
        // а пінів вже нема) юзер бачить "вибрано ..." на disabled-опції - плутанина
        sel.value = '-1';
        // На бекенд шлемо лише коли сам юзер щойно змінив пін-поле - не на первинному рендері
        // сторінки, щоб самим лише відкриттям сторінки не перезаписувати збережений NVS
        const pinFieldChanged = changedFieldId === 'buzzer_pin' ||
            changedFieldId === 'df_rx_pin' || changedFieldId === 'df_tx_pin';
        if (pinFieldChanged) {
            updateParameter('sound_source', '-1');
        }
    }
}

async function renderUI() {
    try {
        const schema = await fetchSchema();
        const lists = schema.dropdown_lists || {};
        const controls = schema.controls || [];
        const sections = schema.sections || [];
        const root = document.getElementById('uiControls');
        
        if (!root) return;
        
        // Create navigation menu
        const navMenu = createNavigationMenu(sections);
        
        // Create section containers
        const sectionContainers = createSectionContainers(sections);
        
        // Set up the UI structure
        root.innerHTML = '';
        root.appendChild(navMenu);
        root.appendChild(sectionContainers);
        
        // Group controls by section
        const controlsBySection = {};
        for (const ctrl of controls) {
            const type = ctrl[0];
            let section = 'general'; // Default section
            
            // Extract section based on control type using model definition
            const modelDef = schema.models[type];
            if (modelDef) {
                const sectionIndex = modelDef.indexOf('section');
                if (sectionIndex !== -1 && sectionIndex + 1 < ctrl.length) {
                    section = ctrl[sectionIndex + 1] || 'general';
                }
            } else {
                // Fallback: section is second-to-last for most controls
                section = ctrl[ctrl.length - 2] || 'general';
            }
            
            if (!controlsBySection[section]) {
                controlsBySection[section] = [];
            }
            controlsBySection[section].push(ctrl);
        }
        
        // Store lists globally for dynamic updates
        globalLists = lists;
        
        // Render controls into their respective sections
        for (const section of sections) {
            const sectionContent = document.getElementById('content-' + section.id);
            if (sectionContent && controlsBySection[section.id]) {
                for (const ctrl of controlsBySection[section.id]) {
                    sectionContent.appendChild(renderControl(ctrl, lists));
                }
                
                // Group settings buttons into a row container
                const settingsButtons = sectionContent.querySelectorAll('.button-settings');
                if (settingsButtons.length > 0) {
                    // Remember the position BEFORE moving any buttons
                    const firstButton = settingsButtons[0];
                    const parent = firstButton.parentNode;
                    const referenceNode = firstButton; // We'll insert before this gets moved
                    
                    const row = document.createElement('div');
                    row.className = 'button-settings-row';
                    
                    // Insert the empty row first at the position of the first button
                    parent.insertBefore(row, referenceNode);
                    
                    // Now move all settings buttons into the row
                    settingsButtons.forEach(btn => {
                        row.appendChild(btn);
                    });
                }
            }
        }
        
        // Initialize firmware_id with correct list based on fw_update_channel
        const channelSelect = document.getElementById('fw_update_channel');
        if (channelSelect) {
            updateFirmwareIdOptions(channelSelect.value);
        }
        
        // Setup visibility listeners and update initial state
        setupVisibilityListeners();
        updateAllVisibilities();
        
        // Load and apply saved section
        const savedSection = loadSavedSection(sections);
        switchSection(savedSection);
        
    } catch (e) {
        console.error('UI render error', e);
    }
}

// Section navigation functionality
let currentSection = '';

function switchSection(sectionId) {
    // Hide all sections
    const allSections = document.querySelectorAll('.section-container');
    allSections.forEach(section => section.classList.remove('active'));
    
    // Hide all nav items active state
    const allNavItems = document.querySelectorAll('.nav-item');
    allNavItems.forEach(item => item.classList.remove('active'));
    
    // Show selected section
    const targetSection = document.getElementById('section-' + sectionId);
    if (targetSection) {
        targetSection.classList.add('active');
    }
    
    // Activate corresponding nav item
    const targetNavItem = document.querySelector(`[data-section="${sectionId}"]`);
    if (targetNavItem) {
        targetNavItem.classList.add('active');
    }
    
    currentSection = sectionId;
    
    // Save current section to localStorage
    try {
        localStorage.setItem('jaam-current-section', sectionId);
    } catch (e) {
        console.warn('Unable to save section to localStorage', e);
    }
}

// Panel visibility functionality
let systemPanelVisible = true;
let alertsPanelVisible = true;
let logsPanelVisible = true;
let logsStreamActive = false;
let logsUpdateInterval = null;
let logsRequestPending = false;
// Bumped on every clear so that /logs-info responses issued before it can be dropped
let logsClearGeneration = 0;

// Tag color mapping for different log types
const logTagColors = {
    'WEB': '#1e88e5',      // Blue
    'API': '#43a047',      // Green
    'DISPLAY': '#fb8c00',  // Orange
    'SOUND': '#e53935',    // Red
    'STORAGE': '#8e24aa',  // Purple
    'HARDWARE': '#00897b', // Teal
    'SETTING': '#5e35b1',  // Deep Purple
    'BATTERY': '#ffd600',  // Amber
    'LIGHT': '#ffb300',    // Orange
    'CLIMATE': '#00bcd4',  // Cyan
    'ANIMATION': '#e91e63',// Pink
    'FIRMWARE': '#2196f3', // Blue
    'ALERT': '#d32f2f',    // Dark Red
    'BRIGHTNESS': '#f57c00', // Deep Orange
    'BUTTON': '#7b1fa2',   // Dark Purple
    'COLOR': '#c2185b',    // Dark Pink
    'DEBUG': '#455a64',    // Blue Grey
    'DIFF': '#1565c0',     // Indigo
    'ERROR': '#b71c1c',    // Dark Red
    'INIT': '#00695c',     // Dark Teal
    'LED': '#ff6f00',      // Orange
    'MAIN': '#0d47a1',     // Dark Blue
    'MDNS': '#558b2f',     // Dark Green
    'MEMORY': '#f57f17',   // Dark Amber
    'REQUEST': '#6a1b9a',  // Dark Purple
    'SENSORS': '#00838f',  // Cyan
    'SETTINGS': '#512da8', // Deep Purple
    'SETUP': '#283593',    // Indigo
    'SIREN': '#c62828',    // Red
    'TEST': '#00796b',     // Teal
    'TIME': '#0277bd',     // Light Blue
    'UPDATE': '#0097a7',   // Cyan
    'WEBSOCKET': '#689f38', // Light Green
    'WIFI': '#388e3c',     // Green
    'DEFAULT': '#757575'   // Grey
};

function formatLogTime(unixTimestamp) {
    // Convert Unix timestamp (seconds) to readable format HH:MM:SS
    const date = new Date(unixTimestamp * 1000);
    const hours = String(date.getHours()).padStart(2, '0');
    const minutes = String(date.getMinutes()).padStart(2, '0');
    const seconds = String(date.getSeconds()).padStart(2, '0');
    return `${hours}:${minutes}:${seconds}`;
}

function getLogTagColor(tag) {
    // Try exact match first
    if (logTagColors[tag]) {
        return logTagColors[tag];
    }
    
    // Try prefix match
    const prefix = tag.split('_')[0] || tag;
    if (logTagColors[prefix]) {
        return logTagColors[prefix];
    }
    
    return logTagColors['DEFAULT'];
}

function toggleLogsPanel() {
    const panel = document.getElementById('logsPanel');
    const button = document.getElementById('logsPanelToggle');
    
    if (!panel || !button) return;
    
    logsPanelVisible = !logsPanelVisible;
    
    if (logsPanelVisible) {
        panel.style.display = 'block';
        button.classList.add('active');
    } else {
        panel.style.display = 'none';
        button.classList.remove('active');
        // Stop streaming when panel is hidden
        if (logsStreamActive) {
            stopLogStream();
        }
    }
    
    // Save state to localStorage
    try {
        localStorage.setItem('jaam-logs-panel-visible', logsPanelVisible);
    } catch (e) {
        console.warn('Unable to save logs panel state to localStorage', e);
    }
}

function toggleLogStream() {
    if (logsStreamActive) {
        stopLogStream();
    } else {
        startLogStream();
    }
}

function startLogStream() {
    const btn = document.getElementById('logsToggleBtn');
    if (!btn) return;
    
    logsStreamActive = true;
    btn.textContent = 'Зупинити';
    btn.classList.add('active');
    
    // Clear previous logs
    const logsContent = document.getElementById('logsContent');
    if (logsContent) {
        logsContent.innerHTML = '';
    }
    
    // Start polling for logs
    updateLogsInfo();
    logsUpdateInterval = setInterval(updateLogsInfo, 1000); // Update every second
}

function stopLogStream() {
    const btn = document.getElementById('logsToggleBtn');
    if (!btn) return;
    
    logsStreamActive = false;
    btn.textContent = 'Показати';
    btn.classList.remove('active');
    
    // Stop polling
    if (logsUpdateInterval) {
        clearInterval(logsUpdateInterval);
        logsUpdateInterval = null;
    }
    
    // Reset pending flag
    logsRequestPending = false;
}

// Shared by every /logs-* request: requireAuth() answers with 302 to /login, fetch
// follows it and returns 200 with HTML, so response.ok alone would not catch an
// expired session
function checkLogsResponse(response, failure) {
    if (response.redirected) {
        throw new Error('SESSION_EXPIRED');
    }
    if (!response.ok) {
        throw new Error(failure + ': ' + response.status);
    }
    return response;
}

function logsErrorMessage(err, fallback) {
    return (err && err.message === 'SESSION_EXPIRED')
        ? 'Сесія закінчилась, увійдіть знову'
        : fallback;
}

function updateLogsInfo() {
    // Skip if previous request is still pending
    if (logsRequestPending) {
        return;
    }
    
    logsRequestPending = true;
    const generation = logsClearGeneration;
    
    // No limit: /logs-info defaults to the whole ring buffer, so the client never
    // has to carry its own copy of MAX_LOGS and drift away from the firmware
    fetch('/logs-info')
        .then(response => checkLogsResponse(response, 'Failed to fetch logs').json())
        .then(data => {
            // A clear that landed while this request was in flight already emptied the
            // device buffer, so these entries are stale and would repaint the panel
            if (generation !== logsClearGeneration) {
                return;
            }
            
            if (!data.logs || !Array.isArray(data.logs)) {
                return;
            }
            
            const logsContent = document.getElementById('logsContent');
            if (!logsContent) return;
            
            if (data.logs.length === 0) {
                // Without this the panel goes blank, e.g. on the poll right after a clear
                logsContent.innerHTML = '<div class="logs-empty">Логи порожні</div>';
                return;
            }
            
            // Clear and rebuild from scratch (circular buffer may overwrite old entries)
            logsContent.innerHTML = '';
            
            for (let i = 0; i < data.logs.length; i++) {
                const log = data.logs[i];
                
                const logEntry = document.createElement('div');
                logEntry.className = 'log-entry';
                logEntry.setAttribute('data-timestamp', log.timestamp);
                
                // Add time element
                const timeElement = document.createElement('span');
                timeElement.className = 'log-time';
                timeElement.textContent = formatLogTime(log.timestamp);
                timeElement.style.color = '#999';
                timeElement.style.marginRight = '8px';
                timeElement.style.fontFamily = 'monospace';
                timeElement.style.fontSize = '0.85em';
                
                const tagColor = getLogTagColor(log.tag);
                const tagElement = document.createElement('span');
                tagElement.className = 'log-tag';
                tagElement.textContent = `[${log.tag}]`;
                tagElement.style.color = tagColor;
                tagElement.style.fontWeight = 'bold';
                
                const messageElement = document.createElement('span');
                messageElement.className = 'log-message';
                messageElement.textContent = log.message;
                
                logEntry.appendChild(timeElement);
                logEntry.appendChild(tagElement);
                logEntry.appendChild(document.createTextNode(' '));
                logEntry.appendChild(messageElement);
                
                logsContent.appendChild(logEntry);
            }
            
            // Auto-scroll to bottom when streaming
            if (logsStreamActive) {
                logsContent.scrollTop = logsContent.scrollHeight;
            }
        })
        .catch(err => {
            console.error('Error fetching logs:', err);
            if (err && err.message === 'SESSION_EXPIRED' && logsStreamActive) {
                // The poll runs once a second and every run would hit the same redirect
                stopLogStream();
            }
            const logsContent = document.getElementById('logsContent');
            if (logsContent) {
                const message = logsErrorMessage(err, 'Помилка при завантаженні логів');
                logsContent.innerHTML = '<div class="logs-error">' + message + '</div>';
            }
        })
        .finally(() => {
            logsRequestPending = false;
        });
}

function clearLogs() {
    const logsContent = document.getElementById('logsContent');

    // Marks every /logs-info request already in flight as stale: the poll runs once a
    // second, and its response would otherwise arrive with the entries just cleared
    logsClearGeneration++;

    // The ring buffer lives on the device, so wiping only the DOM would be undone
    // by the next poll of /logs-info while the stream is running
    fetch('/logs-clear', { method: 'POST' })
        .then(response => {
            checkLogsResponse(response, 'Failed to clear logs');
            if (logsContent) {
                logsContent.innerHTML = '<div class="logs-empty">Логи очищені</div>';
            }
        })
        .catch(err => {
            console.error('Error clearing logs:', err);
            if (logsContent) {
                const message = logsErrorMessage(err, 'Помилка при очищенні логів');
                logsContent.innerHTML = '<div class="logs-error">' + message + '</div>';
            }
        });
}

function formatLogTimestampFull(unixTimestamp) {
    // Full date and time for the exported file: YYYY-MM-DD HH:MM:SS
    // Device clock is set from NTP, so before sync timestamp is 0 - do not print 1970
    if (!unixTimestamp) {
        return '<no time>'.padEnd(19); // same width as YYYY-MM-DD HH:MM:SS, keeps columns aligned
    }
    const date = new Date(unixTimestamp * 1000);
    const year = date.getFullYear();
    const month = String(date.getMonth() + 1).padStart(2, '0');
    const day = String(date.getDate()).padStart(2, '0');
    const hours = String(date.getHours()).padStart(2, '0');
    const minutes = String(date.getMinutes()).padStart(2, '0');
    const seconds = String(date.getSeconds()).padStart(2, '0');
    return `${year}-${month}-${day} ${hours}:${minutes}:${seconds}`;
}

function buildLogsFileName() {
    const now = new Date();
    const stamp = [
        now.getFullYear(),
        String(now.getMonth() + 1).padStart(2, '0'),
        String(now.getDate()).padStart(2, '0'),
        '-',
        String(now.getHours()).padStart(2, '0'),
        String(now.getMinutes()).padStart(2, '0'),
        String(now.getSeconds()).padStart(2, '0')
    ].join('');
    return `jaam-logs-${stamp}.log`;
}

function fetchJsonOrNull(url) {
    // Device info is a nice-to-have in the header: never let it block the export
    return fetch(url).then(r => r.json()).catch(() => null);
}

function fetchDeviceInfo() {
    // Firmware version and hardware type make an exported log self-contained in a bug report.
    // Both come from endpoints the page already uses; dropdown_lists (which holds the human
    // readable board name) is deliberately not requested - it also carries districts, timezones
    // and melodies, too heavy to pull for a single label
    return Promise.all([
        fetchJsonOrNull('/system-info'),
        fetchJsonOrNull('/ui-schema/controls/values')
    ]).then(([systemInfo, controlsValues]) => {
        const info = { version: null, hardware: null };

        if (systemInfo && Array.isArray(systemInfo.system)) {
            // Item layout for the text model: [type, key, label, iconSvg, value]
            const versionItem = systemInfo.system.find(item => item[0] === 'text' && item[1] === 'version');
            if (versionItem) info.version = versionItem[4];
        }
        if (controlsValues && Array.isArray(controlsValues.values)) {
            const hardwareValue = controlsValues.values.find(pair => pair[0] === 'hardware');
            if (hardwareValue) info.hardware = hardwareValue[1];
        }
        return info;
    });
}

function buildLogsText(logs, deviceInfo) {
    // Same layout as the serial output, so exported logs can be compared with the flasher log
    const info = deviceInfo || {};
    const header = [
        `# JAAM device logs`,
        `# Host: ${location.hostname || 'unknown'}`,
        `# Firmware: ${info.version || 'unknown'}`,
        `# Hardware: ${info.hardware !== null && info.hardware !== undefined ? info.hardware : 'unknown'} (HARDWARE setting id)`,
        `# Exported: ${formatLogTimestampFull(Math.floor(Date.now() / 1000))} (browser time)`,
        `# Entries: ${logs.length}`,
        ''
    ];
    const lines = logs.map(log => `${formatLogTimestampFull(log.timestamp)}  [${log.tag}]  ${log.message}`);
    return header.concat(lines).join('\n') + '\n';
}

function downloadLogs() {
    const logsContent = document.getElementById('logsContent');

    // Always fetch a fresh copy: the panel may be collapsed or the stream stopped,
    // in that case the DOM holds nothing to export
    fetch('/logs-info')
        .then(response => checkLogsResponse(response, 'Failed to fetch logs').json())
        .then(data => {
            if (!data.logs || !Array.isArray(data.logs) || data.logs.length === 0) {
                if (logsContent) {
                    logsContent.innerHTML = '<div class="logs-empty">Немає логів для збереження</div>';
                }
                return;
            }

            return fetchDeviceInfo().then(deviceInfo => {
                const blob = new Blob([buildLogsText(data.logs, deviceInfo)], { type: 'text/plain;charset=utf-8' });
                const url = URL.createObjectURL(blob);
                const link = document.createElement('a');
                link.href = url;
                link.download = buildLogsFileName();
                document.body.appendChild(link);
                link.click();
                document.body.removeChild(link);
                URL.revokeObjectURL(url);
            });
        })
        .catch(err => {
            console.error('Error downloading logs:', err);
            if (logsContent) {
                const message = logsErrorMessage(err, 'Помилка при збереженні логів');
                logsContent.innerHTML = '<div class="logs-error">' + message + '</div>';
            }
        });
}

function toggleSystemPanel() {
    const panel = document.getElementById('systemPanel');
    const button = document.getElementById('systemPanelToggle');
    
    if (!panel || !button) return;
    
    systemPanelVisible = !systemPanelVisible;
    
    if (systemPanelVisible) {
        panel.style.display = 'flex';
        button.classList.add('active');
        // Immediately fetch data when panel is expanded
        updateSystemInfo();
    } else {
        panel.style.display = 'none';
        button.classList.remove('active');
    }
    
    // Save state to localStorage
    try {
        localStorage.setItem('jaam-system-panel-visible', systemPanelVisible);
    } catch (e) {
        console.warn('Unable to save system panel state to localStorage', e);
    }
}

function toggleAlertsPanel() {
    const panel = document.getElementById('alertsPanel');
    const button = document.getElementById('alertsPanelToggle');
    
    if (!panel || !button) return;
    
    alertsPanelVisible = !alertsPanelVisible;
    
    if (alertsPanelVisible) {
        panel.style.display = 'block';
        button.classList.add('active');
        // Immediately fetch data when panel is expanded
        updateAlertsInfo();
    } else {
        panel.style.display = 'none';
        button.classList.remove('active');
    }
    
    // Save state to localStorage
    try {
        localStorage.setItem('jaam-alerts-panel-visible', alertsPanelVisible);
    } catch (e) {
        console.warn('Unable to save alerts panel state to localStorage', e);
    }
}

function loadPanelStates() {
    try {
        // Load system panel state
        const systemState = localStorage.getItem('jaam-system-panel-visible');
        if (systemState !== null) {
            systemPanelVisible = systemState === 'true';
        }
        
        // Load alerts panel state
        const alertsState = localStorage.getItem('jaam-alerts-panel-visible');
        if (alertsState !== null) {
            alertsPanelVisible = alertsState === 'true';
        }
        
        // Load logs panel state
        const logsState = localStorage.getItem('jaam-logs-panel-visible');
        if (logsState !== null) {
            logsPanelVisible = logsState === 'true';
        }
    } catch (e) {
        console.warn('Unable to load panel states from localStorage', e);
    }
}

function applyPanelStates() {
    const systemPanel = document.getElementById('systemPanel');
    const systemButton = document.getElementById('systemPanelToggle');
    const alertsPanel = document.getElementById('alertsPanel');
    const alertsButton = document.getElementById('alertsPanelToggle');
    const logsPanel = document.getElementById('logsPanel');
    const logsButton = document.getElementById('logsPanelToggle');
    
    // Apply system panel state
    if (systemPanel && systemButton) {
        if (systemPanelVisible) {
            systemPanel.style.display = 'flex';
            systemButton.classList.add('active');
        } else {
            systemPanel.style.display = 'none';
            systemButton.classList.remove('active');
        }
    }
    
    // Apply alerts panel state
    if (alertsPanel && alertsButton) {
        if (alertsPanelVisible) {
            alertsPanel.style.display = 'block';
            alertsButton.classList.add('active');
        } else {
            alertsPanel.style.display = 'none';
            alertsButton.classList.remove('active');
        }
    }
    
    // Apply logs panel state
    if (logsPanel && logsButton) {
        if (logsPanelVisible) {
            logsPanel.style.display = 'block';
            logsButton.classList.add('active');
        } else {
            logsPanel.style.display = 'none';
            logsButton.classList.remove('active');
        }
    }
}

function createNavigationMenu(sections) {
    const navMenu = document.createElement('div');
    navMenu.className = 'nav-menu';
    
    sections.forEach(section => {
        const navItem = document.createElement('div');
        navItem.className = 'nav-item';
        navItem.setAttribute('data-section', section.id);
        navItem.textContent = section.name;
        navItem.style.borderLeft = '3px solid ' + (section.color || '#ccc');
        
        // Use addEventListener instead of inline onclick
        navItem.addEventListener('click', function() {
            switchSection(section.id);
        });
        
        navMenu.appendChild(navItem);
    });
    
    return navMenu;
}

function createSectionContainers(sections) {
    const fragment = document.createDocumentFragment();
    
    sections.forEach(section => {
        const container = document.createElement('div');
        container.className = 'section-container';
        container.id = 'section-' + section.id;
        
        const header = document.createElement('div');
        header.className = 'section-header';
        header.textContent = section.name;
        header.style.borderColor = section.color || '#ccc';
        
        const content = document.createElement('div');
        content.className = 'section-content';
        content.id = 'content-' + section.id;
        
        container.appendChild(header);
        container.appendChild(content);
        fragment.appendChild(container);
    });
    
    return fragment;
}

function loadSavedSection(sections) {
    try {
        const savedSection = localStorage.getItem('jaam-current-section');
        if (savedSection && sections.find(s => s.id === savedSection)) {
            return savedSection;
        }
    } catch (e) {
        console.warn('Unable to load section from localStorage', e);
    }
    return sections[0]?.id || 'general';
}

// Startup tasks
document.addEventListener('DOMContentLoaded', () => {
    // Only run UI rendering and polling on the main UI page
    const uiControls = document.getElementById('uiControls');
    if (!uiControls) {
        // Editor pages don't have uiControls - skip polling
        return;
    }
    
    loadPanelStates();
    renderUI();
    applyPanelStates();
    updateSystemInfo();
    updateAlertsInfo();
    setInterval(updateSystemInfo, 5000);
    setInterval(updateAlertsInfo, 10000);
});
