package de.mpg.mpimet.yacgui.ui.dialog.collector;

import java.util.EventObject;

import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TabPanel;

public class TabPanelCollectEventListener implements CollectEventListener {
	
	private TabPanel tabPanel;
	
	public TabPanelCollectEventListener(TabPanel tabPanel) {
		this.tabPanel = tabPanel;
	}

	@Override
	public void handleCollectEvent(EventObject e) {
		tabPanel.onCollect();
	}

}
